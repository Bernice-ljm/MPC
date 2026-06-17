#pragma once

#include "add_share.h"
#include <iostream>

// beaver triple类，a、b、c是三个加法秘密分享，且对应的明文满足：ab = c
class Beaver_triple {
  public:
    AddShare a, b, c;

    Beaver_triple(){}
    Beaver_triple(AddShare _a, AddShare _b, AddShare _c) : a(_a), b(_b), c(_c) {}
};