#pragma once

#include "shamir_share.h"

inline unsigned int lagrange_at_zero(const std::vector<unsigned int> &xs,
                                     const std::vector<unsigned int> &ys) {
    unsigned long long result = 0;
    int k = (int)xs.size();
    for (int i = 0; i < k; i++) {
        unsigned long long numerator = 1;
        unsigned long long denominator = 1;
        for (int j = 0; j < k; j++) {
            if (i == j) {
                continue;
            }
            numerator =
                numerator * (ShamirShare::MOD - (xs[j] % ShamirShare::MOD)) % ShamirShare::MOD;
            unsigned int diff = (xs[i] + ShamirShare::MOD - xs[j]) % ShamirShare::MOD;
            denominator = denominator * diff % ShamirShare::MOD;
        }
        unsigned long long lambda =
            numerator * inv((unsigned int)denominator, ShamirShare::MOD) % ShamirShare::MOD;
        result = (result + lambda * ys[i]) % ShamirShare::MOD;
    }
    return (unsigned int)result;
}


/**
 * @brief
 * 从Shamir分享中恢复秘密值，并向所有参与方（包括未参与恢复的参与方）公开，所有参与方会同步调用该函数
 * @param share Shamir秘密分享，仅当party_id 属于 holder_parties，该变量才会被使用
 * @param party_id 当前参与方的ID
 * @param party_num 参与方个数
 * @param holder_parties 参与恢复的参与方ID列表，保证恰好为t+1个
 * @param netio 负责参与方进程间通信
 * @return 返回Shamir分享对应的明文
 */
unsigned int reveal_shamir_share(ShamirShare share, int party_id, int party_num,
                                 std::vector<int> holder_parties, NetIOMP *netio) {
    bool is_holder = false;
    for (int holder : holder_parties) {
        if (party_id == holder) {
            is_holder = true;
            break;
        }
    }

    if (is_holder) {
        for (int i = 0; i < party_num; i++) {
            if (i != party_id) {
                netio->send_data(i, &share.value, sizeof(unsigned int));
            }
        }
    }
    netio->flush_all();

    std::vector<unsigned int> xs(holder_parties.size());
    std::vector<unsigned int> ys(holder_parties.size());
    for (size_t i = 0; i < holder_parties.size(); i++) {
        xs[i] = (unsigned int)(holder_parties[i] + 1);
        if (party_id == holder_parties[i]) {
            ys[i] = share.value;
        } else {
            netio->recv_data(holder_parties[i], &ys[i], sizeof(unsigned int));
        }
    }
    return lagrange_at_zero(xs, ys);
}

/**
 * @brief 计算Shamir分享的加法，保证输入的分享t值一致
 * @param x 第一个Shamir分享
 * @param y 第二个Shamir分享
 * @return 以ShamirShare形式返回加法结果的分享
 */
ShamirShare add(const ShamirShare &x, const ShamirShare &y) {
    // 请实现该函数
    return ShamirShare((x.value + y.value) % ShamirShare::MOD, x.t);
}

/**
 * @brief 计算Shamir分享的乘法，保证输入的分享t值一致
 * @param x 第一个Shamir分享
 * @param y 第二个Shamir分享
 * @param party_id 当前参与方的ID
 * @param party_num 参与方个数
 * @param prg 用于生成随机数的伪随机生成器
 * @param netio 负责参与方进程间通信
 * @return 以ShamirShare形式返回乘法结果的分享
 */
ShamirShare mul(const ShamirShare &x, const ShamirShare &y, int party_id, int party_num,
                emp::PRG *prg, NetIOMP *netio) {
    std::vector<unsigned int> xs(party_num);
    std::vector<unsigned int> lambdas(party_num);
    for (int i = 0; i < party_num; i++) {
        xs[i] = (unsigned int)(i + 1);
    }

    for (int i = 0; i < party_num; i++) {
        unsigned long long numerator = 1;
        unsigned long long denominator = 1;
        for (int j = 0; j < party_num; j++) {
            if (i == j) {
                continue;
            }
            numerator =
                numerator * (ShamirShare::MOD - (xs[j] % ShamirShare::MOD)) % ShamirShare::MOD;
            unsigned int diff = (xs[i] + ShamirShare::MOD - xs[j]) % ShamirShare::MOD;
            denominator = denominator * diff % ShamirShare::MOD;
        }
        lambdas[i] = (unsigned int)(numerator *
                                    inv((unsigned int)denominator, ShamirShare::MOD) %
                                    ShamirShare::MOD);
    }

    unsigned int local_product =
        (unsigned int)(((unsigned long long)x.value * y.value) % ShamirShare::MOD);
    unsigned int weighted_local =
        (unsigned int)(((unsigned long long)local_product * lambdas[party_id]) % ShamirShare::MOD);

    ShamirShare result(0, x.t);
    for (int holder = 0; holder < party_num; holder++) {
        unsigned int secret = (party_id == holder) ? weighted_local : 0;
        ShamirShare partial_share;
        generate_shamir_share(secret, partial_share, x.t, party_id, party_num, holder, prg, netio);
        result = add(result, partial_share);
    }
    return result;
}

