// 本文件展示了AES加解密的使用方法
#include <emp-tool/emp-tool.h>
#include <iostream>
#include <cassert>
#include <cstring>

using namespace std;
using namespace emp;

void demo_basic_aes_operations() {
    cout << "=== AES Basic Operations Demo ===" << endl;
    
    // 创建一个128位密钥 (两个64位整数组成)
    block key = makeBlock(0x0f0e0d0c0b0a0908, 0x0706050403020100);
    cout << "Generated AES Key: " << key << endl;
    
    // 准备明文数据
    block plaintext = makeBlock(0xffeeddccbbaa9988, 0x7766554433221100);
    cout << "Original plaintext: " << plaintext << endl;
    
    // 设置加密密钥
    AES_KEY encrypt_key;
    AES_set_encrypt_key(key, &encrypt_key);
    cout << "Encryption key setup complete" << endl;
    
    // 执行AES加密 (ECB模式)
    block ciphertext = plaintext;  // 复制明文到密文变量
    AES_ecb_encrypt_blks(&ciphertext, 1, &encrypt_key);
    cout << "Encrypted ciphertext: " << ciphertext << endl;
    
    // 设置解密密钥
    AES_KEY decrypt_key;
    AES_set_decrypt_key(key, &decrypt_key);
    cout << "Decryption key setup complete" << endl;
    
    // 执行AES解密
    block decrypted = ciphertext;  // 复制密文到解密变量
    AES_ecb_decrypt_blks(&decrypted, 1, &decrypt_key);
    cout << "Decrypted plaintext: " << decrypted << endl;
    
    // 验证解密是否正确
    if (cmpBlock(&decrypted, &plaintext, 1)) {
        cout << "✓ Decryption successful - matches original plaintext" << endl;
    } else {
        cout << "✗ Decryption failed - does not match original" << endl;
    }
    
    cout << endl;
}

void demo_batch_aes_encryption() {
    cout << "=== Batch AES Encryption Demo ===" << endl;
    
    // 生成随机密钥
    PRG prg;
    block key;
    prg.random_block(&key, 1);
    cout << "Random encryption key: " << key << endl;
    
    // 准备多个数据块进行批量加密
    const int num_blocks = 8;
    block data_array[num_blocks];
    
    // 生成随机数据
    prg.random_block(data_array, num_blocks);
    
    cout << "Original data blocks (" << num_blocks << " blocks):" << endl;
    for (int i = 0; i < num_blocks; i++) {
        cout << "  Block[" << i << "]: " << data_array[i] << endl;
    }
    
    // 设置加密密钥并执行批量加密
    AES_KEY aes_key;
    AES_set_encrypt_key(key, &aes_key);
    cout << "\nPerforming batch encryption..." << endl;
    
    AES_ecb_encrypt_blks(data_array, num_blocks, &aes_key);
    
    cout << "Encrypted data blocks:" << endl;
    for (int i = 0; i < num_blocks; i++) {
        cout << "  Cipher[" << i << "]: " << data_array[i] << endl;
    }
    
    // 批量解密验证
    AES_set_decrypt_key(key, &aes_key);
    cout << "\nPerforming batch decryption..." << endl;
    
    AES_ecb_decrypt_blks(data_array, num_blocks, &aes_key);
    
    cout << "Decrypted data blocks:" << endl;
    for (int i = 0; i < num_blocks; i++) {
        cout << "  Plain[" << i << "]: " << data_array[i] << endl;
    }
    
    cout << "✓ Batch encryption/decryption demonstration completed" << endl;
    cout << endl;
}

int main() {
    cout << "=== AES Usage Demonstration ===" << endl;
    cout << "This demo shows how to use AES encryption/decryption" << endl << endl;
    
    try {
        // 基础AES操作
        demo_basic_aes_operations();
        
        // 批量加密
        demo_batch_aes_encryption();
        
        cout << "=== AES Usage Demonstration Completed Successfully ===" << endl;
        
    } catch (const exception& e) {
        cout << "Error during demonstration: " << e.what() << endl;
        return 1;
    }
    
    return 0;
}