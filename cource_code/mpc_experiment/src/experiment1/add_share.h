#pragma once

#include "utils/multi_party_net_io.h"
#include <emp-tool/emp-tool.h>
#include <iostream>

// 在环Z_{2^32}上定义的两方加法分享
class AddShare {
  public:
    unsigned int value; // 各方持有的秘密分享值

    AddShare(){}
    AddShare(unsigned int _value) : value(_value) {}
};

/**
 * @brief 分享秘密值 secret 给两个参与方，生成加法分享，所有参与方会同步调用该函数
 * @param secret 要分享的秘密值
 * @param share 输出的加法分享结果
 * @param party_id 当前参与方的ID (0 或 1)
 * @param secret_holder_id 持有秘密值的参与方ID (0 或 1)
 * @param prg 用于生成随机数的伪随机生成器
 * @param netio 负责参与方进程间通信
 */
void generate_add_share(unsigned int secret, AddShare &share, int party_id, int secret_holder_id,
                        emp::PRG *prg, NetIOMP *netio) {
    if (party_id == secret_holder_id) {
        // 持有秘密值的参与方生成一个随机数作为自己的分享
        prg->random_data(&share.value, sizeof(unsigned int));
        // 将秘密值与随机数的差发送给另一个参与方
        unsigned int other_share = secret - share.value;
        netio->send_data(1 - party_id, &other_share, sizeof(unsigned int));
    } else {
        // 另一个参与方接收秘密值与随机数的差，作为自己的分享
        netio->recv_data(secret_holder_id, &share.value, sizeof(unsigned int));
    }
}

/**
 * @brief 从加法分享中恢复秘密值，并向所有参与方公开，所有参与方会同步调用该函数
 * @param share 加法分享
 * @param party_id 当前参与方的ID (0 或 1)
 * @param netio 负责参与方进程间通信
 */
unsigned int reveal_add_share(AddShare share, int party_id, NetIOMP *netio) {
    netio->send_data(1 - party_id, &share.value, sizeof(unsigned int));
    unsigned int tmp;
    netio->recv_data(1 - party_id, &tmp, sizeof(unsigned int));
    return share.value + tmp; // 两个参与方的分享值相加即为秘密值
}