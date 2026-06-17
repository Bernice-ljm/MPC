#pragma once

#include "utils/math_function.h"
#include "utils/multi_party_net_io.h"
#include <emp-tool/emp-tool.h>
#include <iostream>

// Z_p上的Shamir秘密分享，p的值由ShamirShare::MOD给定
class ShamirShare {
  public:
    unsigned int value; // 各方持有的秘密分享值
    int t;              // 多项式阶数
    const static unsigned int MOD = 998244353;

    ShamirShare() {}
    ShamirShare(unsigned int _value, int _t) : value(_value), t(_t) {}
};

// 计算给定系数的t次多项式在点x的取值
unsigned int cal_f(const std::vector<unsigned long long> &coeffs, int t, unsigned int x) {
    unsigned long long result = 0;
    unsigned long long pow_x = 1;
    for (int i = 0; i < t + 1; i++) {
        result += coeffs[i] * pow_x;
        result %= ShamirShare::MOD;
        pow_x = (pow_x * x) % ShamirShare::MOD;
    }
    return (unsigned int)result;
}

/**
 * @brief 分享秘密值secret ，生成Shamir分享，所有参与方会同步调用该函数
 * @param secret 要分享的秘密值
 * @param share 输出的Shamir分享结果
 * @param t Shamir分享的多项式阶数t
 * @param party_id 当前参与方的ID
 * @param party_num 参与方个数
 * @param secret_holder_id 持有秘密值的参与方ID
 * @param prg 用于生成随机数的伪随机生成器
 * @param netio 负责参与方进程间通信
 */
void generate_shamir_share(unsigned int secret, ShamirShare &share, int t, int party_id,
                           int party_num, int secret_holder_id, emp::PRG *prg, NetIOMP *netio) {
    if (party_id == secret_holder_id) {
        // x^0 的系数为secret，随机生成 x^1 ~ x^t 的系数
        std::vector<unsigned long long> coeffs(t + 1);
        coeffs[0] = secret % ShamirShare::MOD;
        for (int i = 1; i <= t; i++) {
            unsigned int tmp;
            do {
                prg->random_data(&tmp, sizeof(unsigned int));
            } while (tmp >= ShamirShare::MOD);
            coeffs[i] = tmp;
        }

        // 计算各点的多项式取值并分发
        for (int cur_id = 0; cur_id < party_num; cur_id++) {
            unsigned int x = cur_id + 1; // Party i获得 x = i+1 处的多项式取值
            unsigned int y = cal_f(coeffs, t, x);

            if (cur_id != party_id) {
                netio->send_data(cur_id, &y, sizeof(unsigned int));
            } else {
                share.value = y;
                share.t = t;
            }
        }
    } else {
        netio->recv_data(secret_holder_id, &share.value, sizeof(unsigned int));
        share.t = t;
    }
}