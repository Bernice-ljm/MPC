#include "calculation.h"
#include "config.h"
#include "shamir_share.h"
#include <algorithm>
#include <assert.h>
#include <emp-tool/emp-tool.h>
#include <iostream>
#include <random>
#include <vector>

using namespace std;

/**
 * @brief 测试reveal_shamir_share函数的正确性
 * @param party_id 当前参与方的ID
 * @param party_num 参与方总数
 */
int test1(int party_id, int party_num) {
    cout << "Starting test1..." << endl;

    emp::PRG prg;
    NetIOMP netio(party_id, PORT, party_num);
    const int TEST_COUNT = 1000; // 测试轮数
    bool PASS_FLAG = true;       // 通过标记
    int t = (party_num - 1) / 2; // t取小于n/2的最大值

    // === Shamir秘密分享恢复测试 ===
    for (int test = 0; test < TEST_COUNT; test++) {
        // P0作为秘密持有者生成随机秘密值
        unsigned int secret = 0;
        if (party_id == 0) {
            do {
                prg.random_data(&secret, sizeof(unsigned int));
            } while (secret >= ShamirShare::MOD);
        }

        // 同步秘密值到所有参与方（用于验证）
        if (party_id == 0) {
            for (int i = 1; i < party_num; i++) {
                netio.send_data(i, &secret, sizeof(unsigned int));
            }
        } else {
            netio.recv_data(0, &secret, sizeof(unsigned int));
        }

        // 生成Shamir分享
        ShamirShare share;
        generate_shamir_share(secret, share, t, party_id, party_num, 0, &prg, &netio);

        // P0随机选择t+1个参与方进行恢复
        vector<int> holder_parties;
        if (party_id == 0) {
            // 生成所有参与方ID列表
            vector<int> all_parties;
            for (int i = 0; i < party_num; i++) {
                all_parties.push_back(i);
            }

            // 随机打乱并选择前t+1个
            random_device rd;
            mt19937 gen(rd());
            shuffle(all_parties.begin(), all_parties.end(), gen);

            for (int i = 0; i <= t; i++) {
                holder_parties.push_back(all_parties[i]);
            }
            // 排序
            sort(holder_parties.begin(), holder_parties.end());

            // 将选择结果同步给所有参与方
            for (int i = 1; i < party_num; i++) {
                for (int j = 0; j <= t; j++) {
                    netio.send_data(i, &holder_parties[j], sizeof(int));
                }
            }
        } else {
            // 接收P0的选择
            holder_parties.resize(t + 1);
            for (int j = 0; j <= t; j++) {
                netio.recv_data(0, &holder_parties[j], sizeof(int));
            }
        }
        bool is_holder = false;
        for (int i = 0; i <= t; i++) {
            if (party_id == holder_parties[i])
                is_holder = true;
        }
        if (!is_holder) {
            share.value = 0;
        }

        // 执行秘密恢复
        unsigned int recovered_secret =
            reveal_shamir_share(share, party_id, party_num, holder_parties, &netio);

        // 验证结果
        if (recovered_secret != secret) {
            PASS_FLAG = false;
            cout << "[Party " << party_id << "] Test " << test << " failed!" << endl;
            cout << "  Expected: " << secret << ", Got: " << recovered_secret << endl;
            cout << "  Holder parties: ";
            for (int i = 0; i <= t; i++) {
                cout << holder_parties[i] << " ";
            }
            cout << endl;
            break;
        }
    }

    if (PASS_FLAG) {
        cout << "[Party " << party_id << "] Shamir secret sharing test passed" << endl;
    } else {
        return false;
    }

    cout << "Test1 completed." << endl;
    return PASS_FLAG;
}

/**
 * @brief 测试add和mul函数的正确性
 * @param party_id 当前参与方的ID
 * @param party_num 参与方总数
 */
int test2(int party_id, int party_num) {
    cout << "Starting test2..." << endl;

    emp::PRG prg;
    NetIOMP netio(party_id, PORT, party_num);
    const int TEST_COUNT = 1000; // 测试轮数
    bool PASS_FLAG = true;       // 通过标记
    int t = (party_num - 1) / 2; // t取小于n/2的最大值

    // === 加法测试 ===
    for (int test = 0; test < TEST_COUNT; test++) {
        // 生成两个随机明文值，由P0和P1分别提供
        unsigned int plain[2] = {0, 0};
        if (party_id == 0) {
            do {
                prg.random_data(&plain[0], sizeof(unsigned int));
            } while (plain[0] >= ShamirShare::MOD);
        }
        if (party_id == 1) {
            do {
                prg.random_data(&plain[1], sizeof(unsigned int));
            } while (plain[1] >= ShamirShare::MOD);
        }

        // 同步明文值到所有参与方（用于验证）
        if (party_id == 0) {
            for (int i = 1; i < party_num; i++) {
                netio.send_data(i, &plain[0], sizeof(unsigned int));
            }
        } else if (party_id != 0) {
            netio.recv_data(0, &plain[0], sizeof(unsigned int));
        }

        if (party_id == 1) {
            for (int i = 0; i < party_num; i++) {
                if (i != 1) {
                    netio.send_data(i, &plain[1], sizeof(unsigned int));
                }
            }
        } else if (party_id != 1) {
            netio.recv_data(1, &plain[1], sizeof(unsigned int));
        }

        unsigned int expected_result = (plain[0] + plain[1]) % ShamirShare::MOD;

        // 生成Shamir分享
        ShamirShare a_share, b_share;
        generate_shamir_share(plain[0], a_share, t, party_id, party_num, 0, &prg, &netio);
        generate_shamir_share(plain[1], b_share, t, party_id, party_num, 1, &prg, &netio);

        // 执行加法运算
        ShamirShare result_share = add(a_share, b_share);

        // 恢复结果
        vector<int> holder_parties;
        for (int i = 0; i <= t; i++) {
            holder_parties.push_back(i);
        }
        unsigned int actual_result =
            reveal_shamir_share(result_share, party_id, party_num, holder_parties, &netio);

        // 验证结果
        if (actual_result != expected_result) {
            PASS_FLAG = false;
            cout << "[Party " << party_id << "] Addition test " << test << " failed: expected "
                      << expected_result << ", got " << actual_result << endl;
            break;
        }
    }

    if (PASS_FLAG) {
        cout << "[Party " << party_id << "] Addition test passed" << endl;
    }else{
        return false;
    }

    // === 乘法测试 ===
    for (int test = 0; test < TEST_COUNT && PASS_FLAG; test++) {
        // 生成两个随机明文值，由P0和P1分别提供
        unsigned int plain[2] = {0, 0};
        if (party_id == 0) {
            do {
                prg.random_data(&plain[0], sizeof(unsigned int));
            } while (plain[0] >= ShamirShare::MOD);
        }
        if (party_id == 1) {
            do {
                prg.random_data(&plain[1], sizeof(unsigned int));
            } while (plain[1] >= ShamirShare::MOD);
        }

        // 同步明文值到所有参与方（用于验证）
        if (party_id == 0) {
            for (int i = 1; i < party_num; i++) {
                netio.send_data(i, &plain[0], sizeof(unsigned int));
            }
        } else if (party_id != 0) {
            netio.recv_data(0, &plain[0], sizeof(unsigned int));
        }

        if (party_id == 1) {
            for (int i = 0; i < party_num; i++) {
                if (i != 1) {
                    netio.send_data(i, &plain[1], sizeof(unsigned int));
                }
            }
        } else if (party_id != 1) {
            netio.recv_data(1, &plain[1], sizeof(unsigned int));
        }

        unsigned int expected_result = ((unsigned long long)plain[0] * plain[1]) % ShamirShare::MOD;

        // 生成Shamir分享
        ShamirShare a_share, b_share;
        generate_shamir_share(plain[0], a_share, t, party_id, party_num, 0, &prg, &netio);
        generate_shamir_share(plain[1], b_share, t, party_id, party_num, 1, &prg, &netio);

        // 执行乘法运算
        ShamirShare result_share = mul(a_share, b_share, party_id, party_num, &prg, &netio);

        // 恢复结果
        vector<int> holder_parties;
        for (int i = 0; i <= t; i++) {
            holder_parties.push_back(i);
        }
        unsigned int actual_result =
            reveal_shamir_share(result_share, party_id, party_num, holder_parties, &netio);

        // 验证结果
        if (actual_result != expected_result) {
            PASS_FLAG = false;
            cout << "[Party " << party_id << "] Multiplication test " << test
                      << " failed: expected " << expected_result << ", got " << actual_result
                      << endl;
            break;
        }
    }

    if (PASS_FLAG) {
        cout << "[Party " << party_id << "] Multiplication test passed" << endl;
    } else {
        return false;
    }

    cout << "Test2 completed." << endl;
    return PASS_FLAG;
}

int main(int argc, char **argv) {
    if (argc != 3) {
        cerr << "Usage: " << argv[0] << " <party_id> <party_num>" << endl;
        cerr << "  party_id: [0, party_num - 1]" << endl;
        cerr << "  party_num: total number of parties (>=3)" << endl;
        return 1;
    }

    int party_id = atoi(argv[1]);
    int party_num = atoi(argv[2]);

    if (party_id < 0 || party_id >= party_num) {
        cerr << "Error: party_id must be in range [0, " << party_num - 1 << "]" << endl;
        return 1;
    }

    if (party_num < 3) {
        cerr << "Error: party_num must be at least 3" << endl;
        return 1;
    }

    cout << "MPC experiment2 for party " << party_id << " (total " << party_num << " parties)"
              << endl;
    bool PASS_FLAG = 1;
    PASS_FLAG &= test1(party_id, party_num);
    PASS_FLAG &= test2(party_id, party_num);

    cout << "\nPASS_FLAG = " << PASS_FLAG << endl;
    return !PASS_FLAG;
}