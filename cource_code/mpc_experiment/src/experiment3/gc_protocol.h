#pragma once

#include "garbled_circuit.h"

// 使用混淆电路进行安全多方计算的协议
/**
 * @brief 使用混淆电路进行安全多方计算的协议
 * @param C 要执行的电路
 * @param input_bits 各方的明文输入，保证长度和C中的信息一致
 * @param output_bits 电路的明文输出
 * @param party_id 当前参与方的ID (0 或 1)
 * @param netio 负责参与方进程间通信
 */
void gc_protocol(const Circuit &C, std::vector<unsigned char> &input_bits,
                 std::vector<unsigned char> &output_bits, int party_id, emp::NetIO *netio) {
    GarbledCircuit GC;
    // 生成方生成混淆电路
    if (party_id == 0) {
        emp::PRG prg;
        generate_garbled_circuit(C, GC, &prg);
    }

    // 生成方向执行方发送混淆电路、各方输入对应的密钥/标签
    int input_length = party_id == 0 ? C.input1_num : C.input2_num;
    send_garbled_circuit(C, GC, (bool *)input_bits.data(), party_id, netio);

    // 执行方执行混淆电路
    output_bits.resize(C.output_num);
    if (party_id == 1) {
        execute_garbled_circuit(C, GC, (bool *)output_bits.data(), C.output_num);
    }

    // 同步明文结果
    if (party_id == 1) {
        netio->send_data(output_bits.data(), output_bits.size());
        netio->flush();
    } else if (party_id == 0) {
        netio->recv_data(output_bits.data(), output_bits.size());
    }
}