#include <exception>
#include <iostream>
void test_cpu_mov_add_hlt();
void test_cpu_unknown_opcode();
void test_memory_read_write();
void test_memory_bounds();
int main() {
    try {
        test_cpu_mov_add_hlt();
        test_cpu_unknown_opcode();
        test_memory_read_write();
        test_memory_bounds();
    } catch (const std::exception& e) {
        std::cerr << "[FAIL] " << e.what() << '\n';
        return 1;
    }
    std::cout << "[PASS] All Ovmi tests passed.\n";
    return 0;
}
