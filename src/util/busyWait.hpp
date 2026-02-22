#pragma once

#include <chrono>

// Wait without locks
void busyWait(std::chrono::nanoseconds interval) {
    auto start = std::chrono::steady_clock::now();
    while (std::chrono::steady_clock::now() - start < interval) {
        #if defined(__x86_64__)
            //  compiler intrinsic
            __builtin_ia32_pause();
        #endif
    }
}