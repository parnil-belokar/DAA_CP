#include <iostream>
#include <windows.h>

int main() {
    LARGE_INTEGER freq;
    QueryPerformanceFrequency(&freq);
    std::cout << "QPC Frequency: " << freq.QuadPart << " Hz\n";
    std::cout << "Resolution: " << (1000000000.0 / freq.QuadPart) << " ns\n";
    
    LARGE_INTEGER t1, t2;
    QueryPerformanceCounter(&t1);
    QueryPerformanceCounter(&t2);
    
    while (t1.QuadPart == t2.QuadPart) {
        QueryPerformanceCounter(&t2);
    }
    
    double diffMs = (t2.QuadPart - t1.QuadPart) * 1000.0 / freq.QuadPart;
    std::cout << "Min measurable difference: " << diffMs << " ms\n";
    return 0;
}
