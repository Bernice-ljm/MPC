// 本文件展示了哈希类的使用方法
#include <cassert>
#include <cstring>
#include <emp-tool/emp-tool.h>
#include <iostream>
#include <iomanip>

using namespace std;
using namespace emp;

void demo_basic_hash_operations() {
    cout << "=== Basic Hash Operations Demo ===" << endl;
    
    // 创建一个Hash对象
    Hash hasher;
    cout << "Hash object created" << endl;
    
    // 准备一些测试数据
    string test_data = "Hello!";
    cout << "Input data: \"" << test_data << "\"" << endl;
    cout << "Data length: " << test_data.length() << " bytes" << endl;
    
    // 将数据输入到哈希函数
    hasher.put(test_data.c_str(), test_data.length());
    cout << "Data fed to hash function" << endl;
    
    // 计算哈希值
    unsigned char digest[Hash::DIGEST_SIZE];
    hasher.digest(digest);
    
    // 显示哈希结果
    cout << "Hash digest (hex): ";
    for (int i = 0; i < Hash::DIGEST_SIZE; i++) {
        cout << hex << setfill('0') << setw(2) << (unsigned int)digest[i];
    }
    cout << dec << endl;
    cout << "Digest size: " << Hash::DIGEST_SIZE << " bytes" << endl;
    cout << endl;
}

void demo_hash_with_block_data() {
    cout << "=== Hash with Block Data Demo ===" << endl;
    
    // 生成随机block数据
    PRG prg;
    const int num_blocks = 4;
    block data_blocks[num_blocks];
    prg.random_block(data_blocks, num_blocks);
    
    cout << "Generated " << num_blocks << " random blocks" << endl;
    
    // 使用Hash处理block数据
    Hash block_hasher;
    
    // 方法1: 一次性输入所有数据
    block_hasher.put(data_blocks, num_blocks * sizeof(block));
    
    unsigned char block_digest[Hash::DIGEST_SIZE];
    block_hasher.digest(block_digest);
    
    cout << "\nHash of all blocks together:" << endl;
    cout << "Digest: ";
    for (int i = 0; i < Hash::DIGEST_SIZE; i++) {
        cout << hex << setfill('0') << setw(2) << (unsigned int)block_digest[i];
    }
    cout << dec << endl;
    cout << "Total data hashed: " << (num_blocks * sizeof(block)) << " bytes" << endl;
    cout << endl;
}

void demo_incremental_hashing() {
    cout << "=== Incremental Hashing Demo ===" << endl;
    
    // 演示分步骤添加数据到哈希函数
    Hash incremental_hasher;
    
    // 分多次添加数据
    string part1 = "First part of ";
    string part2 = "the message to ";  
    string part3 = "be hashed incrementally";
    
    cout << "Adding data in parts:" << endl;
    cout << "Part 1: \"" << part1 << "\"" << endl;
    incremental_hasher.put(part1.c_str(), part1.length());
    
    cout << "Part 2: \"" << part2 << "\"" << endl;
    incremental_hasher.put(part2.c_str(), part2.length());
    
    cout << "Part 3: \"" << part3 << "\"" << endl;
    incremental_hasher.put(part3.c_str(), part3.length());
    
    // 计算最终哈希值
    unsigned char incremental_digest[Hash::DIGEST_SIZE];
    incremental_hasher.digest(incremental_digest);
    
    cout << "\nIncremental hash result:" << endl;
    cout << "Combined message: \"" << part1 + part2 + part3 << "\"" << endl;
    cout << "Digest: ";
    for (int i = 0; i < Hash::DIGEST_SIZE; i++) {
        cout << hex << setfill('0') << setw(2) << (unsigned int)incremental_digest[i];
    }
    cout << dec << endl;
    
    // 验证：一次性哈希相同数据应该得到相同结果
    string combined = part1 + part2 + part3;
    Hash verification_hasher;
    verification_hasher.put(combined.c_str(), combined.length());
    
    unsigned char verification_digest[Hash::DIGEST_SIZE];
    verification_hasher.digest(verification_digest);
    
    cout << "\nVerification (hashing combined string at once):" << endl;
    cout << "Digest: ";
    for (int i = 0; i < Hash::DIGEST_SIZE; i++) {
        cout << hex << setfill('0') << setw(2) << (unsigned int)verification_digest[i];
    }
    cout << dec << endl;
    
    // 比较结果
    bool match = (memcmp(incremental_digest, verification_digest, Hash::DIGEST_SIZE) == 0);
    cout << "Results match: " << (match ? "✓ Yes" : "✗ No") << endl;
    cout << endl;
}

int main() {
    cout << "=== Hash Usage Demonstration ===" << endl;
    cout << "This demo shows how to use the Hash class" << endl << endl;

    try {
        // 演示1: 基础哈希操作
        demo_basic_hash_operations();
        
        // 演示2: 对block数据进行哈希
        demo_hash_with_block_data();
        
        // 演示3: 增量哈希
        demo_incremental_hashing();
        
        cout << "=== Hash Usage Demonstration Completed Successfully ===" << endl;
        
    } catch (const exception &e) {
        cout << "Error during demonstration: " << e.what() << endl;
        return 1;
    }

    return 0;
}