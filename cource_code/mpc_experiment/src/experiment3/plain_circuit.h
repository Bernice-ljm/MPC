#pragma once

#include <emp-tool/emp-tool.h>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#define AND_GATE 0
#define XOR_GATE 1
#define NOT_GATE 2

// 电路中的一个逻辑门
struct Gate {
    int in1, in2, out; // 门的输入输出导线id，每个门最多有两个输入导线
    int gate_type;     // 门类型，取值为AND_GATE、XOR_GATE、NOT_GATE

    Gate() {};
    Gate(int i1, int i2, int o, int type) : in1(i1), in2(i2), out(o), gate_type(type) {}
};

// 明文电路类
class Circuit {
  public:
    int gate_num;            // 门数量
    int wire_num;            // 导线数量
    int input1_num;          // 参与方1（party_id==0）的输入导线数量
    int input2_num;          // 参与方2（party_id==1）的输入导线数量
    int output_num;          // 输出导线数量
    std::vector<Gate> gates; // 每个门的信息

    // 从电路文件读取
    void read_from_file(std::string filename) {
        std::ifstream in(filename);
        if (!in.is_open()) {
            throw std::runtime_error("Failed to open circuit file: " + filename);
        }

        gates.clear();

        int x = 0, y = 0, z = 0;
        if (!(in >> gate_num >> wire_num)) {
            throw std::runtime_error("Invalid circuit header: " + filename);
        }
        if (!(in >> x >> y >> z)) {
            throw std::runtime_error("Invalid circuit IO header: " + filename);
        }
        input1_num = x;
        input2_num = y;
        output_num = z;

        gates.reserve(gate_num);
        for (int i = 0; i < gate_num; ++i) {
            int in_cnt = 0, out_cnt = 0;
            if (!(in >> in_cnt >> out_cnt)) {
                throw std::runtime_error("Invalid gate header at index: " + std::to_string(i));
            }
            if (in_cnt > 2 || out_cnt > 1 || in_cnt < 0 || out_cnt < 0) {
                throw std::runtime_error("Unsupported gate with " + std::to_string(in_cnt) +
                                         " inputs and " + std::to_string(out_cnt) +
                                         "outputs at index: " + std::to_string(i));
            }

            int in1 = -1, in2 = -1, out = -1;
            if (!(in >> in1)) {
                throw std::runtime_error("Invalid gate input at index: " + std::to_string(i));
            }
            if (in_cnt == 2) {
                if (!(in >> in2)) {
                    throw std::runtime_error("Invalid gate input at index: " + std::to_string(i));
                }
            }
            if (!(in >> out)) {
                throw std::runtime_error("Invalid gate output at index: " + std::to_string(i));
            }

            std::string type;
            if (!(in >> type)) {
                throw std::runtime_error("Invalid gate type at index: " + std::to_string(i));
            }

            int gate_type = 0;
            if (type == "AND") {
                gate_type = AND_GATE;
            } else if (type == "XOR") {
                gate_type = XOR_GATE;
            } else if (type == "INV") {
                gate_type = NOT_GATE;
            } else {
                throw std::runtime_error("Unknown gate type: " + type);
            }

            gates.emplace_back(in1, in2, out, gate_type);
        }
    }

    // 执行明文电路计算
    void execute_plain_circuit(bool *input1, bool *input2, bool *output) {
        if (input1_num + input2_num + output_num > wire_num) {
            throw std::runtime_error("Input/output size too large for the circuit");
        }

        std::vector<bool> wires(wire_num, false);
        // 将输入导线的值设置为输入
        for (size_t i = 0; i < input1_num; ++i) {
            wires[i] = input1[i];
        }
        for (size_t i = 0; i < input2_num; ++i) {
            wires[input1_num + i] = input2[i];
        }

        // 按照门的顺序计算每个门的输出
        for (const auto &gate : gates) {
            bool in1_val = wires[gate.in1];
            bool in2_val = gate.in2 >= 0 ? wires[gate.in2] : false; // 如果没有第二输入，默认为false
            bool out_val = false;

            switch (gate.gate_type) {
            case AND_GATE:
                out_val = in1_val && in2_val;
                break;
            case XOR_GATE:
                out_val = in1_val ^ in2_val;
                break;
            case NOT_GATE:
                out_val = !in1_val;
                break;
            default:
                throw std::runtime_error("Invalid gate type during execution");
            }

            wires[gate.out] = out_val;
        }

        // 将输出导线的值设置为输出
        for (size_t i = 0; i < output_num; ++i) {
            output[i] = wires[wire_num - output_num + i];
        }
    }
};

/*
电路文件格式：
--------------------------------------------
n m
x y z

(n行) in out [... in_id] [... out_id] type
--------------------------------------------
其中，n为门个数，门的编号为[0, n-1]，m为导线个数，导线的编号为[0, m-1]；
x，y，z分别代表参与方1的输入导线，参与方2的输入导线，输出导线的数量，
其中编号为[0, x-1]的导线是参与方1的输入，编号为[x, x+y-1]的导线是参与方2的输入，编号为[m-z,
m-1]的导线是输出；

后面n行，第i行代表编号为i的门（i从0开始计数）
每行首先输入两个值in和out，代表该门的输入输出导线数，
然后是in个值，表示每个输入导线的id，
然后是out个值，表示每个输出导线的id，
最后是一个字符串type，表示门的类型，取值只有AND，XOR，INV（与门，异或门，非门）
--------------------------------------------
电路已经按照拓扑序排序，即，按照门编号从小到大依次计算，可以保证每条导线在作为输入时是已计算的。
*/