#pragma once

#define __MORE_FLUSH
#define PORT 12345

// 文件路径配置

// 项目根目录，编译时替换
#define PROJECT_ROOT "/home/bernice/secret_computation/cource_code/mpc_experiment"
// Party0的Beaver三元组保存路径
#define BEAVER_TRIPLES_PARTY0_FILE PROJECT_ROOT "/src/experiment1/beaver_triples_party0.data"
// Party1的Beaver三元组保存路径
#define BEAVER_TRIPLES_PARTY1_FILE PROJECT_ROOT "/src/experiment1/beaver_triples_party1.data"
// GC电路文件存放路径
#define CIRCUIT_FILE_DIR                                                                           \
    PROJECT_ROOT                                                                                   \
    "/third_party/emp-tool/emp-tool/circuits/files/bristol_format/"
