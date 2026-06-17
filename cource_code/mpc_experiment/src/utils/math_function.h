// 取模的快速幂算法
unsigned int pow(unsigned int a, unsigned int x, unsigned int MOD) {
    unsigned int result = 1;
    unsigned int base = a % MOD;

    while (x > 0) {
        if (x & 1) {
            result = (unsigned int)(((unsigned long long)result * base) % MOD);
        }
        base = (unsigned int)(((unsigned long long)base * base) % MOD);
        x >>= 1;
    }
    return result;
}

// 求逆元，要求模数为素数
unsigned int inv(unsigned int a, unsigned int MOD) { return pow(a, MOD - 2, MOD); }