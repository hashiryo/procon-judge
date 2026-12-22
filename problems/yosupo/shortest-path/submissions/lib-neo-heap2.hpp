#pragma once
// 実験: lib-neo-radix-peek.hpp を、ヒープの設定を変えて動かす。malloc に OS へ返させず、ヒープに huge page を頼む。
#define HUGE_HEAP 2
#include "_shared/pages/huge_heap.hpp"
#include "lib-neo-radix-peek.hpp"
