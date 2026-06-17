// 本文件展示了使用NetIO类进行双方进程间通信的方法
#include "config.h"
#include <emp-tool/emp-tool.h>
#include <iostream>
#include <string>
#include <vector>

using namespace std;
using namespace emp;

const int BASE_PORT = PORT; // 基础端口号

// 基本的发送和接收功能
void demo_basic_send_recv(NetIO *io, int party_id) {
    cout << "\n=== Party " << party_id << " NetIO Basic Send/Recv Demo ===" << endl;

    string demo_message = "Demo message from Party " + to_string(party_id);
    cout << "Party " << party_id << " prepared message: \"" << demo_message << "\"" << endl;

    // Party 0 先发送，Party 1 先接收，然后交换角色
    if (party_id == 0) {
        cout << ">>> Party 0 sends first (Party 1 receives first)" << endl;

        int msg_len = static_cast<int>(demo_message.length()) + 1; // 包含null terminator
        io->send_data(&msg_len, sizeof(int));
        io->send_data(demo_message.c_str(), msg_len);
        io->flush();

        int recv_len = 0;
        io->recv_data(&recv_len, sizeof(int));
        vector<char> recv_buffer(recv_len);
        io->recv_data(recv_buffer.data(), recv_len);

        cout << "Party 0 received: \"" << recv_buffer.data() << "\"" << endl;
    } else {
        cout << "<<< Party 1 receives first (Party 0 sends first)" << endl;

        int recv_len = 0;
        io->recv_data(&recv_len, sizeof(int));
        vector<char> recv_buffer(recv_len);
        io->recv_data(recv_buffer.data(), recv_len);

        // 当一方向另一方send_data时，另一方必须先recv_data，再调用send_data
        int msg_len = static_cast<int>(demo_message.length()) + 1; // 包含null terminator
        io->send_data(&msg_len, sizeof(int));
        io->send_data(demo_message.c_str(), msg_len);
        io->flush();

        cout << "Party 1 received: \"" << recv_buffer.data() << "\"" << endl;
    }

    cout << "Party " << party_id << " basic send/recv demo finished." << endl;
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
        cerr << "Error: NetIO demo requires exactly 2 parties (party_nums must be 2)" << endl;
        return 1;
    }
    if (party_id < 0 || party_id >= 2) {
        cerr << "Error: party_id must be 0 or 1 for two-party NetIO" << endl;
        return 1;
    }

    cout << "========================================" << endl;
    cout << "NetIO Usage Demo" << endl;
    cout << "Party ID: " << party_id << endl;
    cout << "Base Port: " << BASE_PORT << endl;
    cout << "Protocol: Two-party NetIO" << endl;
    cout << "========================================" << endl;

    try {
        const char *host = (party_id == 0) ? nullptr : "127.0.0.1";
        cout << "\nEstablishing network connection..." << endl;
        cout << "  Party 0 acts as server" << endl;
        cout << "  Party 1 connects as client to 127.0.0.1:" << BASE_PORT << endl;

        NetIO *io = new NetIO(host, BASE_PORT, true);
        io->sync();
        cout << "Network connection established" << endl;

        demo_basic_send_recv(io, party_id);
        io->sync();

        delete io;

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
