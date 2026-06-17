// 本文件展示了OT的使用方法
#include "utils/multi_party_net_io.h"
#include <cstring>
#include <emp-ot/np.h>
#include <emp-tool/emp-tool.h>
#include <iostream>
#include <string>
#include <vector>

using namespace std;
using namespace emp;

const int BASE_PORT = PORT; // 基础端口号

static void print_block_hex(const char *label, const block &b) {
    uint64_t parts[2];
    memcpy(parts, &b, sizeof(parts));
    cout << label << " 0x" << hex << parts[1] << parts[0] << dec;
}

static void demo_ot_setup_and_basic_usage(NetIO *io, int party_id) {
    cout << "\n=== Party " << party_id << " OT Setup and Basic Usage Demo ===" << endl;
    
    // OT参数设置
    const int64_t demo_length = 4;  // 数据个数
    
    cout << "OT Configuration:" << endl;
    cout << "  Length: " << demo_length << " OT instances" << endl;
    cout << "  Each OT transfers one of two " << sizeof(block) << "-byte blocks" << endl;
    
    // 创建OT对象
    cout << "Creating OTNP object..." << endl;
    OTNP<NetIO> ot(io);
    cout << "  OTNP constructor uses template parameter NetIO for communication" << endl;
    cout << "  OT object successfully created" << endl;
    
    if (party_id == 0) {
        // 发送方演示
        cout << "\n[Sender Role Demo]" << endl;
        
        // 准备发送数据，每个OT实例有两个可选值
        vector<block> data0(demo_length), data1(demo_length);
        PRG prg;
        prg.random_block(data0.data(), demo_length);
        prg.random_block(data1.data(), demo_length);
        
        cout << "Sender prepared " << demo_length << " pairs of blocks:" << endl;
        for (int64_t i = 0; i < demo_length; i++) {
            cout << "  OT[" << i << "] option 0: ";
            print_block_hex("", data0[i]);
            cout << endl;
            cout << "  OT[" << i << "] option 1: ";
            print_block_hex("", data1[i]);
            cout << endl;
        }
        
        // 执行OT协议（发送方调用ot.send）
        ot.send(data0.data(), data1.data(), demo_length);
        io->flush();
        
        // 发送明文数据供验证（实际应用中不应该这样做）
        io->send_data(data0.data(), demo_length * sizeof(block));
        io->send_data(data1.data(), demo_length * sizeof(block));
        io->flush();
        
    } else {
        // 接收方演示
        cout << "\n[Receiver Role Demo]" << endl;
        
        // 准备选择位
        bool choices[demo_length];
        PRG prg;
        prg.random_bool(choices, demo_length);
        
        cout << "Receiver's random choices for " << demo_length << " OT instances:" << endl;
        cout << "  Choices: [";
        for (int64_t i = 0; i < demo_length; i++) {
            cout << (choices[i] ? "1" : "0");
            if (i < demo_length - 1) cout << ", ";
        }
        cout << "]" << endl;
        
        // 准备接收缓冲区
        vector<block> received_data(demo_length);
        
        // 执行OT协议（接收方调用ot.recv）
        ot.recv(received_data.data(), choices, demo_length);
        io->flush();
        
        cout << "\nReceived blocks:" << endl;
        for (int64_t i = 0; i < demo_length; i++) {
            cout << "  OT[" << i << "] received (choice=" << (choices[i] ? 1 : 0) << "): ";
            print_block_hex("", received_data[i]);
            cout << endl;
        }
        
        // 验证正确性（仅用于演示）
        cout << "\n[Demo Verification] Checking correctness..." << endl;
        vector<block> reference0(demo_length), reference1(demo_length);
        io->recv_data(reference0.data(), demo_length * sizeof(block));
        io->recv_data(reference1.data(), demo_length * sizeof(block));
        
        int correct_count = 0;
        cout << "Verification results:" << endl;
        for (int64_t i = 0; i < demo_length; i++) {
            const block &expected = choices[i] ? reference1[i] : reference0[i];
            bool correct = cmpBlock(&received_data[i], &expected, 1);
            if (correct) correct_count++;
            
            if (!correct) {
                cout << "    Expected: ";
                print_block_hex("", expected);
                cout << endl;
                cout << "    Received: ";
                print_block_hex("", received_data[i]);
                cout << endl;
            }
        }
        
        cout << "Overall verification: " << correct_count << "/" << demo_length << " correct" << endl;
    }
}

int main(int argc, char **argv) {
    if (argc != 3) {
        cerr << "Usage: " << argv[0] << " <party_id> <party_nums>" << endl;
        cerr << "  party_id: [0, party_nums - 1]" << endl;
        return 1;
    }

    int party_id = atoi(argv[1]);
    int party_num = atoi(argv[2]);

    if (party_num != 2) {
        cerr << "Error: OT requires exactly 2 parties (party_nums must be 2)" << endl;
        return 1;
    }
    if (party_id < 0 || party_id >= 2) {
        cerr << "Error: party_id must be 0 or 1 for two-party OT" << endl;
        return 1;
    }

    cout << "========================================" << endl;
    cout << "Oblivious Transfer Usage Demo" << endl;
    cout << "Party ID: " << party_id << " (" << (party_id == 0 ? "Sender" : "Receiver") << ")" << endl;
    cout << "Base Port: " << BASE_PORT << endl;
    cout << "Protocol: Two-party OT using NetIO" << endl;
    cout << "========================================" << endl;

    try {
        // 建立网络连接
        const char *host = (party_id == 0) ? nullptr : "127.0.0.1";
        cout << "\nEstablishing network connection..." << endl;
        cout << "  Party 0 (sender) acts as server" << endl;
        cout << "  Party 1 (receiver) connects as client to 127.0.0.1:" << BASE_PORT << endl;
        
        NetIO *io = new NetIO(host, BASE_PORT, true);
        io->sync(); // 确保双方都已连接
        cout << "✓ Network connection established" << endl;

        // 演示1: OT用法
        demo_ot_setup_and_basic_usage(io, party_id);

        cout << "\n========================================" << endl;
        cout << "Party " << party_id << " OT usage demo completed successfully!" << endl;
        cout << "========================================" << endl;

        delete io;
        return 0;
        
    } catch (const exception &e) {
        cerr << "Party " << party_id << " error during demo: " << e.what() << endl;
        return 1;
    } catch (...) {
        cerr << "Party " << party_id << " unknown error occurred!" << endl;
        return 1;
    }
}