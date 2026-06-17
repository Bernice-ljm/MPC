#pragma once
#include "config.h"
#include <emp-tool/emp-tool.h>

// 多方网络连接
class NetIOMP {
  public:
    std::vector<std::shared_ptr<emp::NetIO>> ios1;
    std::vector<std::shared_ptr<emp::NetIO>> ios2;
    int party;
    int nParty;
    std::vector<bool> sent;

    NetIOMP(int party, int port, int nParty) {
        this->party = party;
        this->nParty = nParty;
        sent.resize(nParty, false);
        ios1.resize(nParty);
        ios2.resize(nParty);
        for (int i = 0; i < nParty; ++i)
            for (int j = 0; j < nParty; ++j)
                if (i < j) {
                    if (i == party) {
                        usleep(1000);
                        ios1[j] = std::make_shared<emp::NetIO>("127.0.0.1",
                                                               port + 2 * (i * nParty + j), true);
                        ios1[j]->set_nodelay();

                        usleep(1000);
                        ios2[j] = std::make_shared<emp::NetIO>(
                            nullptr, port + 2 * (i * nParty + j) + 1, true);
                        ios2[j]->set_nodelay();
                    } else if (j == party) {
                        usleep(1000);
                        ios1[i] = std::make_shared<emp::NetIO>(nullptr, port + 2 * (i * nParty + j),
                                                               true);
                        ios1[i]->set_nodelay();

                        usleep(1000);
                        ios2[i] = std::make_shared<emp::NetIO>(
                            "127.0.0.1", port + 2 * (i * nParty + j) + 1, true);
                        ios2[i]->set_nodelay();
                    }
                }
    }
    int64_t count() {
        int64_t res = 0;
        for (int i = 0; i < nParty; ++i)
            if (i != party) {
                res += ios1[i]->counter;
                res += ios2[i]->counter;
            }
        return res;
    }

    ~NetIOMP() {}
    void send_data(int dst, const void *data, size_t len) {
        if (dst != party) {
            if (party < dst)
                ios1[dst]->send_data(data, len);
            else
                ios2[dst]->send_data(data, len);
            sent[dst] = true;
        }
#ifdef __MORE_FLUSH
        flush(dst);
#endif
    }
    void recv_data(int src, void *data, size_t len) {
        if (src != party) {
            if (sent[src])
                flush(src);
            if (src < party)
                ios1[src]->recv_data(data, len);
            else
                ios2[src]->recv_data(data, len);
        }
    }
    std::shared_ptr<emp::NetIO> &get(size_t idx, bool b = false) {
        if (b)
            return ios1[idx];
        else
            return ios2[idx];
    }
    void flush(int idx) {
        if (party < idx)
            ios1[idx]->flush();
        else
            ios2[idx]->flush();
    }
    void flush_all() {
        for (int i = 0; i < nParty; ++i)
            if (i != party) {
                ios1[i]->flush();
                ios2[i]->flush();
            }
    }
    void sync() {
        for (int i = 0; i < nParty; ++i)
            for (int j = 0; j < nParty; ++j)
                if (i < j) {
                    if (i == party) {
                        ios1[j]->sync();
                        ios2[j]->sync();
                    } else if (j == party) {
                        ios1[i]->sync();
                        ios2[i]->sync();
                    }
                }
    }
};