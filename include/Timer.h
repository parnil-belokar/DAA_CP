#pragma once
#ifdef _WIN32
#include <windows.h>
#else
#include <chrono>
#endif

class Timer {
public:
    Timer() {
#ifdef _WIN32
        QueryPerformanceFrequency(&freq);
#endif
        start();
    }

    void start() {
#ifdef _WIN32
        QueryPerformanceCounter(&startTime);
#else
        startChrono = std::chrono::high_resolution_clock::now();
#endif
    }

    double getElapsedMs() const {
#ifdef _WIN32
        LARGE_INTEGER endTime;
        QueryPerformanceCounter(&endTime);
        return static_cast<double>(endTime.QuadPart - startTime.QuadPart) * 1000.0 / freq.QuadPart;
#else
        auto endChrono = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double, std::milli> diff = endChrono - startChrono;
        return diff.count();
#endif
    }

private:
#ifdef _WIN32
    LARGE_INTEGER freq;
    LARGE_INTEGER startTime;
#else
    std::chrono::time_point<std::chrono::high_resolution_clock> startChrono;
#endif
};
