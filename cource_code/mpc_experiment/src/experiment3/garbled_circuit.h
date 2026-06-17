#pragma once

#include "plain_circuit.h"
#include <emp-ot/np.h>
#include <emp-tool/emp-tool.h>
#include <array>
#include <cstring>
#include <vector>

// 混淆电路类，存储混淆电路、密钥/标签等信息
class GarbledCircuit {
  public:
    std::vector<std::array<emp::block, 2>> wire_labels;
    std::vector<std::vector<emp::block>> garbled_tables;
    std::vector<emp::block> active_wire_labels;
    std::vector<std::array<emp::block, 2>> output_labels;

    GarbledCircuit() {}
    void resize(const Circuit &C) {
        wire_labels.resize(C.wire_num);
        garbled_tables.resize(C.gate_num);
        active_wire_labels.resize(C.wire_num);
        output_labels.resize(C.output_num);
    }
    // 请自行定义GarbledCircuit类
};
inline void normalize_label(emp::block &label, bool bit) {
    uint64_t words[2];
    std::memcpy(words, &label, sizeof(emp::block));
    words[0] = (words[0] & ~1ULL) | (bit ? 1ULL : 0ULL);
    std::memcpy(&label, words, sizeof(emp::block));
}

inline bool sample_permutation_bit(emp::PRG *prg) {
    unsigned char random_byte = 0;
    prg->random_data(&random_byte, sizeof(random_byte));
    return (random_byte & 1U) != 0;
}

inline emp::block hash_gate_labels(const emp::block &label1, const emp::block &label2, int gate_id,
                                   int row_id) {
    emp::Hash hash;
    hash.put(&label1, sizeof(emp::block));
    hash.put(&label2, sizeof(emp::block));
    hash.put(&gate_id, sizeof(int));
    hash.put(&row_id, sizeof(int));
    unsigned char digest[emp::Hash::DIGEST_SIZE];
    hash.digest(digest);
    emp::block out;
    std::memcpy(&out, digest, sizeof(emp::block));
    return out;
}

inline emp::block hash_gate_label(const emp::block &label, int gate_id, int row_id) {
    return hash_gate_labels(label, emp::zero_block, gate_id, row_id);
}

/**
 * @brief 混淆电路生成方调用，根据明文电路生成混淆电路
 * @param C 明文电路类
 * @param GC 混淆电路类
 * @param prg 用于生成随机数的伪随机生成器
 */
void generate_garbled_circuit(const Circuit &C, GarbledCircuit &GC, emp::PRG *prg) {
    // 请实现该函数
    GC.resize(C);

    for (int wire = 0; wire < C.wire_num; wire++) {
        prg->random_block(&GC.wire_labels[wire][0], 1);
        prg->random_block(&GC.wire_labels[wire][1], 1);
        bool permutation_bit = sample_permutation_bit(prg);
        normalize_label(GC.wire_labels[wire][0], permutation_bit);
        normalize_label(GC.wire_labels[wire][1], !permutation_bit);
    }

    for (int gate_id = 0; gate_id < C.gate_num; gate_id++) {
        const Gate &gate = C.gates[gate_id];
        if (gate.gate_type == NOT_GATE) {
            GC.garbled_tables[gate_id].resize(2);
            for (int in = 0; in < 2; in++) {
                bool out = !static_cast<bool>(in);
                int row = emp::getLSB(GC.wire_labels[gate.in1][in]) ? 1 : 0;
                emp::block mask = hash_gate_label(GC.wire_labels[gate.in1][in], gate_id, row);
                GC.garbled_tables[gate_id][row] = mask ^ GC.wire_labels[gate.out][out ? 1 : 0];
            }
        } else {
            GC.garbled_tables[gate_id].resize(4);
            for (int in1 = 0; in1 < 2; in1++) {
                for (int in2 = 0; in2 < 2; in2++) {
                    bool out = gate.gate_type == AND_GATE ? static_cast<bool>(in1 & in2)
                                                          : static_cast<bool>(in1 ^ in2);
                    int row = (emp::getLSB(GC.wire_labels[gate.in1][in1]) ? 2 : 0) |
                              (emp::getLSB(GC.wire_labels[gate.in2][in2]) ? 1 : 0);
                    emp::block mask = hash_gate_labels(GC.wire_labels[gate.in1][in1],
                                                       GC.wire_labels[gate.in2][in2], gate_id, row);
                    GC.garbled_tables[gate_id][row] =
                        mask ^ GC.wire_labels[gate.out][out ? 1 : 0];
                }
            }
        }
    }

    for (int i = 0; i < C.output_num; i++) {
        int wire_id = C.wire_num - C.output_num + i;
        GC.output_labels[i][0] = GC.wire_labels[wire_id][0];
        GC.output_labels[i][1] = GC.wire_labels[wire_id][1];
    }
}

/**
 * @brief
 * 混淆电路生成方和执行方共同调用，
 * 混淆电路生成方将混淆电路、各方输入对应的密钥/标签发送给混淆电路执行方，
 * party_id为0的一方是生成方，party_id为1的一方是执行方
 * @param C 明文电路类
 * @param GC 混淆电路类
 * @param input 各个参与方的输入
 * @param party_id 当前参与方的ID (0 或 1)
 * @param netio 负责参与方进程间通信
 */
void send_garbled_circuit(const Circuit &C, GarbledCircuit &GC, bool *input, int party_id,
                          emp::NetIO *netio) {
    // 请实现该函数
    GC.resize(C);
    int input1_num = C.input1_num;
    int input2_num = C.input2_num;

    if (party_id == 0) {
        for (int gate_id = 0; gate_id < C.gate_num; gate_id++) {
            netio->send_data(GC.garbled_tables[gate_id].data(),
                             GC.garbled_tables[gate_id].size() * sizeof(emp::block));
        }
        netio->send_data(GC.output_labels.data(),
                         GC.output_labels.size() * sizeof(std::array<emp::block, 2>));
        for (int i = 0; i < input1_num; i++) {
            emp::block label = GC.wire_labels[i][input[i] ? 1 : 0];
            netio->send_data(&label, sizeof(emp::block));
        }
        netio->flush();

        emp::OTNP<emp::NetIO> ot(netio);
        std::vector<emp::block> msg0(input2_num), msg1(input2_num);
        for (int i = 0; i < input2_num; i++) {
            int wire_id = input1_num + i;
            msg0[i] = GC.wire_labels[wire_id][0];
            msg1[i] = GC.wire_labels[wire_id][1];
        }
        ot.send(msg0.data(), msg1.data(), input2_num);
        netio->flush();
    } else {
        for (int gate_id = 0; gate_id < C.gate_num; gate_id++) {
            GC.garbled_tables[gate_id].resize(C.gates[gate_id].gate_type == NOT_GATE ? 2 : 4);
            netio->recv_data(GC.garbled_tables[gate_id].data(),
                             GC.garbled_tables[gate_id].size() * sizeof(emp::block));
        }
        netio->recv_data(GC.output_labels.data(),
                         GC.output_labels.size() * sizeof(std::array<emp::block, 2>));
        for (int i = 0; i < input1_num; i++) {
            netio->recv_data(&GC.active_wire_labels[i], sizeof(emp::block));
        }

        emp::OTNP<emp::NetIO> ot(netio);
        std::vector<emp::block> received(input2_num);
        ot.recv(received.data(), input, input2_num);
        netio->flush();
        for (int i = 0; i < input2_num; i++) {
            GC.active_wire_labels[input1_num + i] = received[i];
        }
    }
}

/**
 * @brief 混淆电路执行方，根据获得的密钥/标签执行混淆电路
 * @param C 明文电路类
 * @param GC 混淆电路类
 * @param output_bits 电路的明文输出
 * @param output_length 输出长度
 */
void execute_garbled_circuit(const Circuit &C, GarbledCircuit &GC, bool *output_bits,
                             int output_length) {
    // 请实现该函数
    for (int gate_id = 0; gate_id < C.gate_num; gate_id++) {
        const Gate &gate = C.gates[gate_id];
        if (gate.gate_type == NOT_GATE) {
            int row = emp::getLSB(GC.active_wire_labels[gate.in1]) ? 1 : 0;
            emp::block mask = hash_gate_label(GC.active_wire_labels[gate.in1], gate_id, row);
            GC.active_wire_labels[gate.out] = GC.garbled_tables[gate_id][row] ^ mask;
        } else {
            int row = (emp::getLSB(GC.active_wire_labels[gate.in1]) ? 2 : 0) |
                      (emp::getLSB(GC.active_wire_labels[gate.in2]) ? 1 : 0);
            emp::block mask = hash_gate_labels(GC.active_wire_labels[gate.in1],
                                               GC.active_wire_labels[gate.in2], gate_id, row);
            GC.active_wire_labels[gate.out] = GC.garbled_tables[gate_id][row] ^ mask;
        }
    }

    for (int i = 0; i < output_length; i++) {
        int wire_id = C.wire_num - C.output_num + i;
        if (emp::cmpBlock(&GC.active_wire_labels[wire_id], &GC.output_labels[i][0], 1)) {
            output_bits[i] = false;
        } else {
            output_bits[i] = true;
        }
    }
}
