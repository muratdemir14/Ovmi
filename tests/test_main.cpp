#include <exception>
#include <iostream>
void test_cpu_mov_add_hlt();
void test_cpu_unknown_opcode();
void test_real_mode_mov_add_branch_hlt();
void test_real_mode_stack();
void test_real_mode_segments_and_rep_movsb();
void test_real_mode_interrupt_vector_and_iret();
void test_ia32_register_aliasing_and_control_state();
void test_ia32_gdt_descriptor_decode();
void test_ia32_gdt_memory_lookup();
void test_ia32_protected_mode_segment_loading();
void test_ia32_real_to_protected_transition_and_32bit_execution();
void test_ia32_idt_interrupt_and_iret_roundtrip();
void test_ia32_exception_error_code_delivery();
void test_ia32_task_register_loads_32bit_tss();
void test_ia32_ring3_interrupt_stack_switch_and_iret();
void test_ia32_ring3_software_int_respects_gate_dpl();
void test_ia32_ring3_software_int_dpl3_gate_roundtrip();
void test_ia32_ring3_cannot_execute_mov_cr();
void test_ia32_mov_byte_word_memory_operands();
void test_ia32_paging32_translation_and_ad_bits();
void test_ia32_paging32_user_supervisor_fault_and_cr2();
void test_ia32_paging32_write_protect();
void test_real_mode_group1_immediate_and_moffs();
void test_memory_read_write();
void test_memory_bounds();
void test_port_bus();
void test_vga_text();
void test_disk_image();
void test_boot_sector_loader();
int main() {
    try {
        test_cpu_mov_add_hlt();
        test_cpu_unknown_opcode();
        test_real_mode_mov_add_branch_hlt();
        test_real_mode_stack();
        test_real_mode_segments_and_rep_movsb();
        test_real_mode_interrupt_vector_and_iret();
        test_ia32_register_aliasing_and_control_state();
        test_ia32_gdt_descriptor_decode();
        test_ia32_gdt_memory_lookup();
        test_ia32_protected_mode_segment_loading();
        test_ia32_real_to_protected_transition_and_32bit_execution();
        test_ia32_idt_interrupt_and_iret_roundtrip();
        test_ia32_exception_error_code_delivery();
        test_ia32_task_register_loads_32bit_tss();
        test_ia32_ring3_interrupt_stack_switch_and_iret();
        test_ia32_ring3_software_int_respects_gate_dpl();
        test_ia32_ring3_software_int_dpl3_gate_roundtrip();
        test_ia32_ring3_cannot_execute_mov_cr();
        test_ia32_mov_byte_word_memory_operands();
        test_ia32_paging32_translation_and_ad_bits();
        test_ia32_paging32_user_supervisor_fault_and_cr2();
        test_ia32_paging32_write_protect();
        test_real_mode_group1_immediate_and_moffs();
        test_memory_read_write();
        test_memory_bounds();
        test_port_bus();
        test_vga_text();
        test_disk_image();
        test_boot_sector_loader();
    } catch (const std::exception& e) {
        std::cerr << "[FAIL] " << e.what() << '\n';
        return 1;
    }
    std::cout << "[PASS] All Ovmi tests passed.\n";
    return 0;
}
