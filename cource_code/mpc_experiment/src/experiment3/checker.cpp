#include "config.h"
#include "gc_protocol.h"
#include "plain_circuit.h"
#include "utils/multi_party_net_io.h"

using namespace std;

string circuit_file = "adder_32bit.txt"; // 电路文件名

string bools_to_string(bool *bits, int length) {
    string s;
    s.reserve(length);
    for (int i = 0; i < length; i++) {
        s.push_back(bits[i] ? '1' : '0');
    }
    return s;
};

/**
 * @brief 测试混淆电路运行的正确性
 * @param party_id 当前参与方的ID (0 或 1)
 */
int test1(int party_id) {
    cout << "Starting test1..." << endl;

    emp::PRG prg;
    emp::NetIO netio(party_id == 0 ? "127.0.0.1" : nullptr, PORT, true);

    const int TEST_COUNT = 50;               // 测试轮数
    bool PASS_FLAG = 1;                      // 通过标记

    Circuit circuit;
    string circuit_path = CIRCUIT_FILE_DIR + circuit_file;
    circuit.read_from_file(circuit_path);

    int input1_len = circuit.input1_num; // party 0 输入长度
    int input2_len = circuit.input2_num; // party 1 输入长度
    int output_len = circuit.output_num; // 输出长度

    for (int test = 0; test < TEST_COUNT; ++test) {
        // 1. 两方各自生成自己的输入
        vector<unsigned char> input1_bits(input1_len);
        vector<unsigned char> input2_bits(input2_len);
        if (party_id == 0) {
            // party0 生成 input1
            for (int i = 0; i < input1_len; ++i) {
                input1_bits[i] = static_cast<unsigned char>(prg() & 1);
            }
        } else {
            // party1 生成 input2
            for (int i = 0; i < input2_len; ++i) {
                input2_bits[i] = static_cast<unsigned char>(prg() & 1);
            }
        }

        // 2. 混淆电路执行
        vector<unsigned char> gc_output_bits(output_len);
        gc_protocol(circuit, party_id == 0 ? input1_bits : input2_bits, gc_output_bits, party_id,
                    &netio);

        // 3. 交换明文输入
        if (party_id == 0) {
            // 发送自己的输入给对方，并接收对方的输入
            netio.send_data(input1_bits.data(), input1_bits.size());
            netio.flush();

            netio.recv_data(input2_bits.data(), input2_bits.size());
        } else {
            // 先接收对方的输入，再发送自己的输入给对方，避免阻塞
            netio.recv_data(input1_bits.data(), input1_bits.size());

            netio.send_data(input2_bits.data(), input2_bits.size());
            netio.flush();
        }

        // 4. 明文电路执行
        vector<unsigned char> plain_output_bits(output_len);
        circuit.execute_plain_circuit((bool *)input1_bits.data(), (bool *)input2_bits.data(),
                                      (bool *)plain_output_bits.data());

        // 5. 比较明文电路输出与混淆电路输出
        bool equal = true;
        for (int i = 0; i < output_len; ++i) {
            if (plain_output_bits[i] != gc_output_bits[i]) {
                equal = false;
                break;
            }
        }

        // 6. 如果不相等，输出日志并break
        if (!equal) {
            PASS_FLAG = 0;

            string in1_str = bools_to_string((bool *)input1_bits.data(), input1_bits.size());
            string in2_str = bools_to_string((bool *)input2_bits.data(), input2_bits.size());
            string plain_out_str =
                bools_to_string((bool *)plain_output_bits.data(), plain_output_bits.size());
            string gc_out_str =
                bools_to_string((bool *)gc_output_bits.data(), gc_output_bits.size());

            cout << "Round " << test << ":" << endl;
            cout << "  Party0 input : " << in1_str << endl;
            cout << "  Party1 input : " << in2_str << endl;
            cout << "  Plain output : " << plain_out_str << endl;
            cout << "  GC    output : " << gc_out_str << endl;
            break;
        }
    }

    if (PASS_FLAG) {
        cout << "[Party " << party_id << "] Garbled Circuit test passed" << endl;
    } else {
        return false;
    }

    cout << "Test1 completed." << endl;

    return PASS_FLAG;
}

int main(int argc, char **argv) {
    if (argc != 3) {
        cerr << "Usage: " << argv[0] << " <party_id> <party_nums>" << endl;
        cerr << "  party_id: [0, party_nums - 1]" << endl;
        return 1;
    }

    int party_id = atoi(argv[1]);
    if (party_id != 0 && party_id != 1) {
        cerr << "Error: party_id must be 0 or 1" << endl;
        return 1;
    }
    bool PASS_FLAG = 1;

    cout << "MPC experiment3 for party " << party_id << endl;
    PASS_FLAG &= test1(party_id);

    cout << "\nPASS_FLAG = " << PASS_FLAG << endl;
    return !PASS_FLAG;
}