#include "add_share.h"
#include "beaver_triple.h"
#include "calculation.h"
#include "config.h"
#include <assert.h>
#include <emp-tool/emp-tool.h>
#include <fstream>
#include <iostream>

using namespace std;

/**
 * @brief 从文件读取beaver triples
 * @param party_id 当前参与方的ID (0 或 1)
 * @param beaver_triples 输出的beaver triples向量
 * @param count 需要读取的数量
 * @return 是否读取成功
 */
bool load_beaver_triples(int party_id, vector<Beaver_triple> &beaver_triples, int count) {
    const char *filename =
        (party_id == 0) ? BEAVER_TRIPLES_PARTY0_FILE : BEAVER_TRIPLES_PARTY1_FILE;

    ifstream file(filename, ios::binary);
    if (!file.is_open()) {
        cerr << "[Party " << party_id << "] Error: Cannot open beaver triples file: " << filename
             << endl;
        return false;
    }

    beaver_triples.clear();
    beaver_triples.reserve(count);

    for (int i = 0; i < count; i++) {
        unsigned int x, y, z;
        file.read(reinterpret_cast<char *>(&x), sizeof(unsigned int));
        file.read(reinterpret_cast<char *>(&y), sizeof(unsigned int));
        file.read(reinterpret_cast<char *>(&z), sizeof(unsigned int));

        if (file.fail()) {
            cerr << "[Party " << party_id << "] Error: Failed to read beaver triple " << i << endl;
            file.close();
            return false;
        }

        beaver_triples.emplace_back(AddShare(x), AddShare(y), AddShare(z));
    }

    file.close();
    return true;
}

/**
 * @brief 测试add和mul函数的正确性
 * @param party_id 当前参与方的ID (0 或 1)
 */
int test1(int party_id) {
    cout << "Starting test1..." << endl;

    emp::PRG prg;
    NetIOMP netio(party_id, PORT, 2);
    const int TEST_COUNT = 1000; // 测试轮数
    bool PASS_FLAG = 1;          // 通过标记

    // 从文件读取Beaver triples
    vector<Beaver_triple> beaver_triples;
    if (!load_beaver_triples(party_id, beaver_triples, TEST_COUNT)) {
        cerr << "[Party " << party_id
             << "] Failed to load beaver triples! Run beaver_triples_gen first." << endl;
        return 0;
    }

    // === 加法测试 ===
    for (int test = 0; test < TEST_COUNT; test++) {
        // 第一步：生成随机明文并直接交换计算基准结果，plain[i] 由参与方 i 生成
        unsigned int plain[2];
        prg.random_data(&plain[party_id], sizeof(unsigned int));
        netio.send_data(1 - party_id, &plain[party_id], sizeof(unsigned int));
        netio.recv_data(1 - party_id, &plain[1 - party_id], sizeof(unsigned int));
        unsigned int expected_result = plain[0] + plain[1];

        // 第二步：生成加法分享并使用calculate.h中的函数计算
        AddShare a_share, b_share;
        generate_add_share(plain[0], a_share, party_id, 0, &prg, &netio);
        generate_add_share(plain[1], b_share, party_id, 1, &prg, &netio);
        AddShare result_share = add(a_share, b_share);
        unsigned int actual_result = reveal_add_share(result_share, party_id, &netio);

        // 比较结果
        if (actual_result != expected_result) {
            PASS_FLAG = 0;
            cout << "[Party " << party_id << "] Addition test " << test << " failed: expected "
                 << expected_result << ", got " << actual_result << endl;
            break;
        }
    }
    if (PASS_FLAG) {
        cout << "[Party " << party_id << "] Addition test passed" << endl;
    } else {
        return false;
    }

    // === 乘法测试 ===
    for (int test = 0; test < TEST_COUNT; test++) {
        // 第一步：生成随机明文并直接交换计算基准结果，plain[i] 由参与方 i 生成
        unsigned int plain[2];
        prg.random_data(&plain[party_id], sizeof(unsigned int));
        netio.send_data(1 - party_id, &plain[party_id], sizeof(unsigned int));
        netio.recv_data(1 - party_id, &plain[1 - party_id], sizeof(unsigned int));
        unsigned int expected_result = plain[0] * plain[1];

        // 第二步：生成加法分享并使用calculate.h中的函数计算
        AddShare a_share, b_share;
        generate_add_share(plain[0], a_share, party_id, 0, &prg, &netio);
        generate_add_share(plain[1], b_share, party_id, 1, &prg, &netio);
        AddShare result_share = mul(a_share, b_share, beaver_triples[test], party_id, &netio);
        unsigned int actual_result = reveal_add_share(result_share, party_id, &netio);

        // 比较结果
        if (actual_result != expected_result) {
            PASS_FLAG = 0;
            cout << "[Party " << party_id << "] Multiplication test " << test
                 << " failed: expected " << expected_result << ", got " << actual_result << endl;
            break;
        }
    }
    if (PASS_FLAG) {
        cout << "[Party " << party_id << "] Multiplication test passed" << endl;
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

    cout << "MPC experiment1 for party " << party_id << endl;

    PASS_FLAG &= test1(party_id);

    cout << "\nPASS_FLAG = " << PASS_FLAG << endl;
    return !PASS_FLAG;
}