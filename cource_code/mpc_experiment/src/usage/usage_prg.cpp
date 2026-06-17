// 本文件展示了PRG的基本使用方法
#include <emp-tool/emp-tool.h>
#include <iostream>
#include <vector>

using namespace std;
using namespace emp;

void demo_basic_prg_operations() {
    cout << "=== PRG Basic Operations Demo ===" << endl;

    PRG prg;

    // 生成随机block
    block rand_block;
    prg.random_block(&rand_block, 1);
    cout << "Random block: " << rand_block << endl;

    // 生成随机bool数组
    const int bool_len = 16;
    bool rand_bools[bool_len];
    prg.random_bool(rand_bools, bool_len);
    cout << "Random bools: [";
    for (int i = 0; i < bool_len; i++) {
        cout << (rand_bools[i] ? 1 : 0);
        if (i < bool_len - 1) cout << ", ";
    }
    cout << "]" << endl;

    // 生成随机字节
    const int byte_len = 16;
    vector<unsigned char> rand_bytes(byte_len);
    prg.random_data(rand_bytes.data(), byte_len);
    cout << "Random bytes: [";
    for (int i = 0; i < byte_len; i++) {
        cout << static_cast<int>(rand_bytes[i]);
        if (i < byte_len - 1) cout << ", ";
    }
    cout << "]" << endl;

    cout << "PRG basic usage demonstration completed" << endl;
    cout << endl;
}

int main() {
    cout << "=== PRG Usage Demonstration ===" << endl;
    cout << "This demo shows how to use PRG for random data generation" << endl << endl;

    try {
        demo_basic_prg_operations();
        cout << "=== PRG Usage Demonstration Completed Successfully ===" << endl;
    } catch (const exception &e) {
        cout << "Error during demonstration: " << e.what() << endl;
        return 1;
    }

    return 0;
}
