#include "beaver_triple.h"
#include "config.h"
#include <emp-tool/emp-tool.h>
#include <fstream>
#include <iostream>
#include <sys/stat.h>

// 模拟可信第三方，生成beaver triples
int main(int argc, char **argv) {
    int num = 1000;
    emp::PRG prg;

    // 打开输出文件
    std::ofstream file0(BEAVER_TRIPLES_PARTY0_FILE, std::ios::binary);
    std::ofstream file1(BEAVER_TRIPLES_PARTY1_FILE, std::ios::binary);

    if (!file0.is_open() || !file1.is_open()) {
        std::cerr << "Error: Cannot open output files!" << std::endl;
        return 1;
    }

    for (int i = 0; i < num; i++) {
        unsigned int x, y, z;
        prg.random_data(&x, sizeof(unsigned int));
        prg.random_data(&y, sizeof(unsigned int));
        z = x * y;

        unsigned int x0, y0, z0;
        prg.random_data(&x0, sizeof(unsigned int));
        prg.random_data(&y0, sizeof(unsigned int));
        prg.random_data(&z0, sizeof(unsigned int));

        unsigned int x1, y1, z1;
        x1 = x - x0;
        y1 = y - y0;
        z1 = z - z0;

        // 将party0的分享写入文件
        file0.write(reinterpret_cast<const char *>(&x0), sizeof(unsigned int));
        file0.write(reinterpret_cast<const char *>(&y0), sizeof(unsigned int));
        file0.write(reinterpret_cast<const char *>(&z0), sizeof(unsigned int));

        // 将party1的分享写入文件
        file1.write(reinterpret_cast<const char *>(&x1), sizeof(unsigned int));
        file1.write(reinterpret_cast<const char *>(&y1), sizeof(unsigned int));
        file1.write(reinterpret_cast<const char *>(&z1), sizeof(unsigned int));
    }

    file0.close();
    file1.close();

    std::cout << "Beaver triples generated successfully!" << std::endl;
    std::cout << "Party 0 file: " << BEAVER_TRIPLES_PARTY0_FILE << std::endl;
    std::cout << "Party 1 file: " << BEAVER_TRIPLES_PARTY1_FILE << std::endl;

    return 0;
}