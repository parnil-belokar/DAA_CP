#include <iostream>
#include <chrono>

int main() {
    auto t1 = std::chrono::high_resolution_clock::now();
    auto t2 = std::chrono::high_resolution_clock::now();
    while (t1 == t2) {
        t2 = std::chrono::high_resolution_clock::now();
    }
    std::chrono::duration<double, std::milli> diff = t2 - t1;
    std::cout << "High res clock resolution: " << diff.count() << " ms\n";
    
    auto s1 = std::chrono::steady_clock::now();
    auto s2 = std::chrono::steady_clock::now();
    while (s1 == s2) {
        s2 = std::chrono::steady_clock::now();
    }
    std::chrono::duration<double, std::milli> sdiff = s2 - s1;
    std::cout << "Steady clock resolution: " << sdiff.count() << " ms\n";
    
    return 0;
}
