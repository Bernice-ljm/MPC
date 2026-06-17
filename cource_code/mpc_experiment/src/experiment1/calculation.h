#pragma once

#include "add_share.h"
#include "beaver_triple.h"

/**
 * @brief 计算两方加法分享的加法
 * @param x 第一个加法分享
 * @param y 第二个加法分享
 * @return 以AddShare形式返回加法结果的分享
 */
AddShare add(const AddShare &x, const AddShare &y) {
    // 请实现该函数
    return AddShare(x.value + y.value);
}

/**
 * @brief 借助 Beaver 三元组，计算两方加法分享的乘法
 * @param x 第一个加法分享
 * @param y 第二个加法分享
 * @param BT Beaver 三元组
 * @param party_id 当前参与方的ID (0 或 1)
 * @param netio 负责参与方进程间通信
 * @return 以AddShare形式返回乘法结果的分享
 */
AddShare mul(const AddShare &x, const AddShare &y, const Beaver_triple &BT, int party_id,
             NetIOMP *netio) {
    AddShare d_share(x.value - BT.a.value);
    AddShare e_share(y.value - BT.b.value);
    unsigned int d = reveal_add_share(d_share, party_id, netio);
    unsigned int e = reveal_add_share(e_share, party_id, netio);

    unsigned int result = BT.c.value + d * BT.b.value + e * BT.a.value;
    if (party_id == 0) {
        result += d * e;
    }
    return AddShare(result);
}

