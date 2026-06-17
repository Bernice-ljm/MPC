// 本文件展示了使用NetIOMP类进行多方进程间通信的方法
#include "utils/multi_party_net_io.h"
#include <chrono>
#include <iostream>
#include <string>
#include <vector>

using namespace std;
using namespace emp;

const int BASE_PORT = PORT; // 基础端口号
int PARTY_NUM;              // 参与方总数

// 演示基本的发送和接收功能
void demo_basic_send_recv(NetIOMP *netio, int party_id) {
    cout << "\n=== Party " << party_id << " Basic Send/Recv Demo ===" << endl;

    string demo_message = "Demo message from Party " + to_string(party_id);
    cout << "Party " << party_id << " prepared message: \"" << demo_message << "\"" << endl;
    
    // 每轮由一个party发送给其他所有party
    for (int sender = 0; sender < PARTY_NUM; sender++) {
        if (sender == party_id) {
            // 当前party作为发送方演示
            cout << ">>> Party " << party_id << " demonstrating broadcast sending..." << endl;

            for (int receiver = 0; receiver < PARTY_NUM; receiver++) {
                if (receiver == party_id)
                    continue;

                string msg = demo_message + " -> Party " + to_string(receiver);  
                int msg_len = msg.length() + 1; // 包含null terminator

                cout << "  Sending to Party " << receiver << ": \"" << msg << "\"" << endl;
                
                // 发送方调用send_data，需要指定接受方id和信息长度
                netio->send_data(receiver, &msg_len, sizeof(int));
                netio->send_data(receiver, msg.c_str(), msg_len);
                
                cout << "    -> Length sent: " << msg_len << " bytes" << endl;
                cout << "    -> Message sent: " << msg.length() << " chars + null terminator" << endl;
            }
            // 刷新缓冲区确保数据发送
            netio->flush_all();

        } else {
            // 当前party作为接收方演示
            cout << "<<< Party " << party_id << " demonstrating receive from Party " << sender << "..." << endl;

            // 发送方调用recv_data，需要指定发送方id和信息长度
            int msg_len = 0;
            netio->recv_data(sender, &msg_len, sizeof(int));
            cout << "  Received length: " << msg_len << " bytes" << endl;

            char *recv_buffer = new char[msg_len];
            netio->recv_data(sender, recv_buffer, msg_len);
            cout << "  Received message: \"" << recv_buffer << "\"" << endl;
            
            cout << "<<< Party " << party_id << " receive demonstration completed" << endl;
            delete[] recv_buffer;
        }
    }

    cout << "Party " << party_id << " basic send/recv demo finished." << endl;
}

// 演示数据统计和监控
void demo_communication_statistics(NetIOMP *netio, int party_id) {
    cout << "\n=== Party " << party_id << " Communication Statistics Demo ===" << endl;

    // 获取通信量统计
    int64_t bytes_before = netio->count();
    cout << "Communication bytes before demo: " << bytes_before << endl;

    // 发送一些演示数据来展示统计功能
    string stats_msg = "Statistics demo data from Party " + to_string(party_id);
    
    for (int target = 0; target < PARTY_NUM; target++) {
        if (target == party_id) continue;
        
        int msg_len = stats_msg.length() + 1;
        netio->send_data(target, &msg_len, sizeof(int));
        netio->send_data(target, stats_msg.c_str(), msg_len);
    }
    
    // 接收来自其他parties的数据
    for (int source = 0; source < PARTY_NUM; source++) {
        if (source == party_id) continue;
        
        int recv_len;
        netio->recv_data(source, &recv_len, sizeof(int));
        char *buffer = new char[recv_len];
        netio->recv_data(source, buffer, recv_len);
        delete[] buffer;
    }

    // 获取更新后的统计
    int64_t bytes_after = netio->count();
    cout << "Communication bytes after demo: " << bytes_after << endl;
    cout << "Bytes transferred in this demo: " << (bytes_after - bytes_before) << endl;
    
    // 计算平均每个连接的数据量
    int num_connections = PARTY_NUM - 1;
    if (num_connections > 0) {
        cout << "Average bytes per connection: " << ((bytes_after - bytes_before) / num_connections) << endl;
    }

    cout << "Party " << party_id << " communication statistics demo finished." << endl;
}

int main(int argc, char **argv) {
    if (argc != 3) {
        cerr << "Usage: " << argv[0] << " <party_id> <party_nums>" << endl;
        cerr << "  party_id: [0, party_nums - 1]" << endl;
        return 1;
    }

    int party_id = atoi(argv[1]);
    PARTY_NUM = atoi(argv[2]);

    if (party_id < 0 || party_id >= PARTY_NUM) {
        cerr << "Error: party_id must be between 0 and " << (PARTY_NUM - 1) << endl;
        return 1;
    }

    cout << "========================================" << endl;
    cout << "NetIOMP Usage Demo" << endl;
    cout << "Party ID: " << party_id << endl;
    cout << "Base Port: " << BASE_PORT << endl;
    cout << "Number of Parties: " << PARTY_NUM << endl;
    cout << "========================================" << endl;

    try {
        // 创建NetIOMP实例进行演示
        cout << "\nParty " << party_id << " initializing NetIOMP..." << endl;
        cout << "  Constructor: NetIOMP(party_id=" << party_id 
             << ", base_port=" << BASE_PORT << ", num_parties=" << PARTY_NUM << ")" << endl;
        
        // NetIOMP实例会占用从BASE_PORT开始的2*PARTY_NUM个端口进行通信
        NetIOMP *netio = new NetIOMP(party_id, BASE_PORT, PARTY_NUM);
        cout << "Party " << party_id << " NetIOMP initialization successful." << endl;
        netio->sync();

        // 演示1: 基本发送接收
        demo_basic_send_recv(netio, party_id);
        netio->sync();  // 每个演示后同步

        // 演示2: 通信统计
        demo_communication_statistics(netio, party_id);
        netio->sync();

        delete netio;

        cout << "========================================" << endl;
        cout << "Party " << party_id << " NetIO usage demo completed!" << endl;
        cout << "========================================" << endl;

        return 0;

    } catch (const exception &e) {
        cerr << "Party " << party_id << " error during demo: " << e.what() << endl;
        return 1;
    } catch (...) {
        cerr << "Party " << party_id << " unknown error occurred!" << endl;
        return 1;
    }
}