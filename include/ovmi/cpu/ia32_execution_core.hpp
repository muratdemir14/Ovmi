#pragma once
#include "ovmi/cpu/ia32_registers.hpp"
#include "ovmi/cpu/ia32_paging.hpp"
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>

namespace ovmi {

// Small, independently testable IA-32 transition/execution core.
// It deliberately implements a documented instruction subset, not a full x86 CPU.
class Ia32ExecutionCore {
public:
    explicit Ia32ExecutionCore(Memory& memory) : memory_(memory), protected_(regs_, memory_), paging_(memory) {}

    Ia32RegisterFile& registers() noexcept { return regs_; }
    const Ia32RegisterFile& registers() const noexcept { return regs_; }
    bool protected_mode() const noexcept { return protected_.enabled(); }
    bool halted() const noexcept { return halted_; }
    const std::string& last_error() const noexcept { return error_; }
    const Ia32SegmentCache& segment_cache(Ia32Segment s) const noexcept { return protected_.cache(s); }
    bool load_protected_segment(Ia32Segment s, std::uint16_t selector, unsigned cpl=0) { return protected_.load_segment(s, selector, cpl); }
    bool deliver_interrupt(std::uint8_t vector) { try { enter_interrupt(vector, std::nullopt, false); error_.clear(); return true; } catch (const std::exception& e) { error_=e.what(); return false; } }
    bool deliver_exception(std::uint8_t vector, std::uint32_t error_code) { try { enter_interrupt(vector, error_code, false); error_.clear(); return true; } catch (const std::exception& e) { error_=e.what(); return false; } }
    bool deliver_exception_without_error_code(std::uint8_t vector) { try { enter_interrupt(vector, std::nullopt, false); error_.clear(); return true; } catch (const std::exception& e) { error_=e.what(); return false; } }
    bool return_from_interrupt() { try { execute_iret(); error_.clear(); return true; } catch (const std::exception& e) { error_=e.what(); return false; } }
    bool load_task_register(std::uint16_t selector) {
        try {
            if (!protected_.enabled()) throw std::runtime_error("LTR requires Protected Mode");
            Ia32Selector sel{selector};
            if (sel.index() == 0U || sel.uses_ldt()) throw std::runtime_error("TR requires a non-null GDT selector");
            auto descriptor = read_ia32_gdt_descriptor(memory_, regs_.gdtr(), sel);
            if (!descriptor) throw std::runtime_error("Null TSS descriptor");
            const auto& d = *descriptor;
            if (!d.system() || d.type() != 9U)
                throw std::runtime_error("LTR requires an available 32-bit TSS descriptor");
            if (!d.present()) throw std::runtime_error("TSS descriptor is not present");
            if (d.limit < 0x67U) throw std::runtime_error("32-bit TSS limit is smaller than 0x67");
            if (!memory_.contains(d.base, 0x68U)) throw std::out_of_range("TSS body outside guest memory");
            tr_selector_ = selector;
            tr_base_ = d.base;
            tr_limit_ = d.limit;
            // Loading TR marks an available TSS descriptor busy.
            if (d.type() == 9U) memory_.write8(static_cast<std::uint64_t>(regs_.gdtr().base) + sel.index()*8U + 5U,
                                               static_cast<std::uint8_t>(d.access | 2U));
            error_.clear();
            return true;
        } catch (const std::exception& e) { error_ = e.what(); return false; }
    }
    std::uint16_t task_register_selector() const noexcept { return tr_selector_; }
    std::uint32_t ring0_stack_pointer() const { if (!tr_selector_) throw std::runtime_error("TR is not loaded"); return memory_.read32(static_cast<std::uint64_t>(tr_base_) + 4U); }
    std::uint16_t ring0_stack_segment() const { if (!tr_selector_) throw std::runtime_error("TR is not loaded"); return static_cast<std::uint16_t>(memory_.read32(static_cast<std::uint64_t>(tr_base_) + 8U)); }

    void reset_real_mode(std::uint16_t cs = 0, std::uint16_t ip = 0x7C00) noexcept {
        regs_.reset();
        regs_.set_segment(Ia32Segment::CS, cs);
        regs_.set_eip(ip);
        halted_ = false;
        error_.clear();
        operand32_ = false;
    }

    void step() {
        if (halted_ || !error_.empty()) return;
        try {
            operand32_ = false;
            std::uint8_t op = fetch8();
            if (op == 0x66) { operand32_ = true; op = fetch8(); }
            if (op == 0x90) return;
            if (op == 0xF4) { if(protected_.enabled() && current_cpl()!=0U) throw std::runtime_error("HLT requires CPL 0"); halted_ = true; return; }
            if (op == 0xCF) { execute_iret(); return; }
            if (op == 0xCD) { enter_interrupt(fetch8(), std::nullopt, true); return; }

            if (op == 0x0F) {
                const auto second = fetch8();
                if (second == 0x01) { execute_group_0f01(); return; } // LGDT
                if (second == 0x22 || second == 0x20) { execute_control_move(second); return; }
                throw std::runtime_error("Unsupported 0F opcode in IA-32 core");
            }

            if (op == 0xEA) { execute_far_jump(); return; }

            // Accumulator OR immediate is useful to set CR0.PE during the
            // architecturally ordered real-mode transition.
            if (op == 0x0D && !protected_.enabled()) {
                const std::uint32_t imm = effective_operand32() ? fetch32() : fetch16();
                if (operand32_) regs_.set_gpr(0, regs_.gpr(0) | imm);
                else regs_.set_gpr16(0, static_cast<std::uint16_t>(regs_.gpr16(0) | imm));
                return;
            }

            if (protected_.enabled() && code_default32()) {
                if (op >= 0xB8 && op <= 0xBF) {
                    regs_.set_gpr(op - 0xB8, effective_operand32() ? fetch32() : fetch16());
                    return;
                }
                if (op >= 0x40 && op <= 0x47) {
                    const unsigned r = op - 0x40;
                    const auto old = regs_.gpr(r);
                    regs_.set_gpr(r, old + 1U);
                    update_add_flags(old, 1U, regs_.gpr(r));
                    return;
                }
                if (op == 0x05) {
                    const auto imm = effective_operand32() ? fetch32() : fetch16();
                    const auto old = regs_.gpr(0);
                    regs_.set_gpr(0, old + imm);
                    update_add_flags(old, imm, regs_.gpr(0));
                    return;
                }
                if (op == 0x88 || op == 0x8A || op == 0x89 || op == 0x8B) {
                    const auto modrm=fetch8();
                    const unsigned mod=modrm>>6U, reg=(modrm>>3U)&7U, rm=modrm&7U;
                    const bool byte_op=(op==0x88||op==0x8A);
                    const unsigned width=byte_op?1U:(effective_operand32()?4U:2U);
                    if(mod==3U) {
                        if(byte_op) {
                            if(op==0x88) regs_.set_gpr8(rm,regs_.gpr8(reg));
                            else regs_.set_gpr8(reg,regs_.gpr8(rm));
                        } else if(width==2U) {
                            if(op==0x89) regs_.set_gpr16(rm,regs_.gpr16(reg));
                            else regs_.set_gpr16(reg,regs_.gpr16(rm));
                        } else {
                            if(op==0x89) regs_.set_gpr(rm,regs_.gpr(reg));
                            else regs_.set_gpr(reg,regs_.gpr(rm));
                        }
                    } else {
                        const auto linear=decode_modrm_address(modrm,width);
                        if(op==0x88||op==0x89) write_linear(linear,regs_.gpr(reg),width);
                        else {
                            const auto value=read_linear(linear,width);
                            if(byte_op) regs_.set_gpr8(reg,static_cast<std::uint8_t>(value));
                            else if(width==2U) regs_.set_gpr16(reg,static_cast<std::uint16_t>(value));
                            else regs_.set_gpr(reg,value);
                        }
                    }
                    return;
                }
            }
            throw std::runtime_error("Unsupported opcode in IA-32 execution core");
        } catch (const Ia32PageFault& fault) {
            try { enter_interrupt(14U, fault.error_code, false); }
            catch (const std::exception& delivery_error) { error_ = delivery_error.what(); }
        } catch (const std::exception& e) {
            error_ = e.what();
        }
    }

    void run(std::uint64_t instruction_limit) {
        for (std::uint64_t i = 0; i < instruction_limit && !halted_ && error_.empty(); ++i) step();
    }

private:
    std::uint8_t fetch8() {
        const auto cs = regs_.segment(Ia32Segment::CS);
        std::uint64_t address;
        if (protected_.enabled() && protected_.cache(Ia32Segment::CS).valid) {
            const auto& c = protected_.cache(Ia32Segment::CS);
            if (regs_.eip() > c.limit) throw std::out_of_range("CS limit exceeded");
            address = static_cast<std::uint64_t>(c.base) + regs_.eip();
        } else {
            address = (static_cast<std::uint64_t>(cs) << 4U) + (regs_.eip() & 0xFFFFU);
        }
        const auto physical = paging_.translate(static_cast<std::uint32_t>(address), false, current_cpl()==3U);
        if (!memory_.contains(physical,1)) throw std::out_of_range("Paged instruction fetch outside guest memory");
        const auto value = memory_.read8(physical);
        regs_.set_eip(protected_.enabled() ? regs_.eip() + 1U : (regs_.eip() + 1U) & 0xFFFFU);
        return value;
    }
    std::uint16_t fetch16() { const auto a=fetch8(); return static_cast<std::uint16_t>(a | (static_cast<std::uint16_t>(fetch8()) << 8U)); }
    std::uint32_t fetch32() { const auto a=fetch16(); return static_cast<std::uint32_t>(a) | (static_cast<std::uint32_t>(fetch16()) << 16U); }

    std::uint32_t decode_modrm_address(std::uint8_t modrm,unsigned width) {
        const unsigned mod=modrm>>6U, rm=modrm&7U;
        std::uint32_t offset=0; bool uses_stack_segment=false;
        if(rm==4U) {
            const auto sib=fetch8(); const unsigned scale=sib>>6U, index=(sib>>3U)&7U, base=sib&7U;
            if(index!=4U) offset+=regs_.gpr(index) << scale;
            if(mod==0U && base==5U) offset+=fetch32();
            else { offset+=regs_.gpr(base); uses_stack_segment=(base==4U||base==5U); }
        } else if(mod==0U && rm==5U) offset=fetch32();
        else { offset=regs_.gpr(rm); uses_stack_segment=(rm==4U||rm==5U); }
        if(mod==1U) offset+=static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(fetch8())));
        else if(mod==2U) offset+=fetch32();
        const auto segment=uses_stack_segment?Ia32Segment::SS:Ia32Segment::DS;
        const auto& cache=protected_.cache(segment);
        if(!cache.valid || offset>cache.limit || (width-1U)>cache.limit-offset) throw std::out_of_range("Data segment limit violation");
        const std::uint64_t linear=static_cast<std::uint64_t>(cache.base)+offset;
        if(linear>0xFFFFFFFFULL) throw std::out_of_range("Linear address overflow");
        return static_cast<std::uint32_t>(linear);
    }
    std::uint32_t read_linear(std::uint32_t linear,unsigned width) {
        std::uint32_t value=0;
        for(unsigned i=0;i<width;++i) {
            const auto physical=paging_.translate(linear+i,false,current_cpl()==3U);
            if(!memory_.contains(physical,1)) throw std::out_of_range("Paged data read outside guest memory");
            value|=static_cast<std::uint32_t>(memory_.read8(physical))<<(i*8U);
        }
        return value;
    }
    void write_linear(std::uint32_t linear,std::uint32_t value,unsigned width) {
        for(unsigned i=0;i<width;++i) {
            const auto physical=paging_.translate(linear+i,true,current_cpl()==3U);
            if(!memory_.contains(physical,1)) throw std::out_of_range("Paged data write outside guest memory");
            memory_.write8(physical,static_cast<std::uint8_t>(value>>(i*8U)));
        }
    }

    void execute_group_0f01() {
        if(protected_.enabled() && current_cpl()!=0U) throw std::runtime_error("LGDT requires CPL 0");
        const auto m = fetch8();
        const unsigned mod = m >> 6U, ext = (m >> 3U) & 7U, rm = m & 7U;
        if (ext != 2U || mod == 3U) throw std::runtime_error("Only memory LGDT (0F 01 /2) is implemented");
        std::uint64_t address = 0;
        if (protected_.enabled()) {
            if (mod == 0U && rm == 5U) address = fetch32();
            else throw std::runtime_error("LGDT currently supports [disp32] in 32-bit address mode");
        } else {
            if (mod == 0U && rm == 6U) address = (static_cast<std::uint64_t>(regs_.segment(Ia32Segment::DS)) << 4U) + fetch16();
            else throw std::runtime_error("LGDT currently supports [disp16] in real mode");
        }
        if (!memory_.contains(address, 6)) throw std::out_of_range("LGDT operand outside guest memory");
        DescriptorTableRegister gdtr;
        gdtr.limit = static_cast<std::uint16_t>(memory_.read8(address) | (static_cast<std::uint16_t>(memory_.read8(address+1)) << 8U));
        gdtr.base = static_cast<std::uint32_t>(memory_.read8(address+2)) |
                    (static_cast<std::uint32_t>(memory_.read8(address+3)) << 8U) |
                    (static_cast<std::uint32_t>(memory_.read8(address+4)) << 16U) |
                    (static_cast<std::uint32_t>(memory_.read8(address+5)) << 24U);
        regs_.set_gdtr(gdtr);
    }

    void execute_control_move(std::uint8_t opcode) {
        if(protected_.enabled() && current_cpl()!=0U) throw std::runtime_error("MOV CR requires CPL 0");
        const auto m = fetch8();
        if ((m >> 6U) != 3U) throw std::runtime_error("MOV CR requires a GPR operand");
        const unsigned gpr = m & 7U;
        const unsigned control=(m>>3U)&7U;
        if(control!=0U && control!=2U && control!=3U) throw std::runtime_error("Unsupported control register");
        if(opcode==0x22) {
            if(control==0U) {
                const auto value=regs_.gpr(gpr);
                if((value&(1U<<31U)) && !(value&1U)) throw std::runtime_error("CR0.PG requires CR0.PE");
                protected_.set_cr0(value);
                paging_.set_enabled((value&(1U<<31U))!=0);
                paging_.set_write_protect((value&(1U<<16U))!=0);
            } else if(control==3U) {
                regs_.set_control(3,regs_.gpr(gpr));
                paging_.set_cr3(regs_.gpr(gpr));
            } else throw std::runtime_error("MOV to CR2 is not supported");
        } else {
            regs_.set_gpr(gpr,control==2U?paging_.cr2():control==3U?paging_.cr3():regs_.control(0));
        }
    }

    void execute_far_jump() {
        std::uint32_t offset;
        std::uint16_t selector;
        if (effective_operand32()) { offset = fetch32(); selector = fetch16(); }
        else { offset = fetch16(); selector = fetch16(); }
        if (protected_.enabled()) {
            if (!protected_.load_segment(Ia32Segment::CS, selector, current_cpl()))
                throw std::runtime_error(protected_.last_error());
            const auto& cs = protected_.cache(Ia32Segment::CS);
            regs_.set_eip(cs.flags & 4U ? offset : (offset & 0xFFFFU));
        } else {
            regs_.set_segment(Ia32Segment::CS, selector);
            regs_.set_eip(offset & 0xFFFFU);
        }
    }

    std::uint32_t stack_linear(std::uint32_t offset, std::size_t length, bool write) {
        const auto& ss=protected_.cache(Ia32Segment::SS);
        if (!ss.valid || offset > ss.limit || length-1U > ss.limit-offset) throw std::out_of_range("SS limit violation or invalid stack cache");
        const std::uint64_t address=static_cast<std::uint64_t>(ss.base)+offset;
        if (!memory_.contains(address,length)) throw std::out_of_range("Stack access outside guest memory");
        const auto physical=paging_.translate(static_cast<std::uint32_t>(address),write,current_cpl()==3U);
        if (!memory_.contains(physical,length)) throw std::out_of_range("Paged stack access outside guest memory");
        return physical;
    }
    void push32(std::uint32_t value) { auto sp=regs_.gpr(4)-4U; memory_.write32(stack_linear(sp,4,true),value); regs_.set_gpr(4,sp); }
    std::uint32_t pop32() { auto sp=regs_.gpr(4); auto v=memory_.read32(stack_linear(sp,4,false)); regs_.set_gpr(4,sp+4U); return v; }
    void enter_interrupt(std::uint8_t vector, std::optional<std::uint32_t> error_code, bool software_int) {
        if (!protected_.enabled()) throw std::runtime_error("Protected-mode IDT delivery requested while PE=0");
        const auto& idtr=regs_.idtr(); const std::uint32_t off=static_cast<std::uint32_t>(vector)*8U;
        if (off+7U>idtr.limit) throw std::out_of_range("IDT vector exceeds IDTR limit");
        const std::uint64_t a=static_cast<std::uint64_t>(idtr.base)+off;
        if (!memory_.contains(a,8)) throw std::out_of_range("IDT gate outside guest memory");
        const std::uint16_t offset_low=static_cast<std::uint16_t>(memory_.read8(a)|(static_cast<std::uint16_t>(memory_.read8(a+1))<<8U));
        const std::uint16_t selector=static_cast<std::uint16_t>(memory_.read8(a+2)|(static_cast<std::uint16_t>(memory_.read8(a+3))<<8U));
        const std::uint8_t access=memory_.read8(a+5); const std::uint16_t offset_high=static_cast<std::uint16_t>(memory_.read8(a+6)|(static_cast<std::uint16_t>(memory_.read8(a+7))<<8U));
        const unsigned gate_type=access&0x0FU;
        const unsigned gate_dpl=(access>>5U)&3U;
        if(software_int && current_cpl()>gate_dpl) throw std::runtime_error("Software INT denied by IDT gate DPL");
        if ((access&0x80U)==0 || (access&0x10U)!=0 || (gate_type!=0x0EU && gate_type!=0x0FU)) throw std::runtime_error("IDT entry is not a present 32-bit interrupt/trap gate");
        const std::uint32_t target=static_cast<std::uint32_t>(offset_low)|(static_cast<std::uint32_t>(offset_high)<<16U);
        const unsigned old_cpl=current_cpl();
        const auto target_descriptor=read_ia32_gdt_descriptor(memory_,regs_.gdtr(),Ia32Selector{selector});
        if(!target_descriptor || !target_descriptor->executable() || !target_descriptor->present())
            throw std::runtime_error("IDT target is not a present code segment");
        const unsigned new_cpl=target_descriptor->dpl();
        if(new_cpl>old_cpl) throw std::runtime_error("Interrupt gate cannot transfer to a less privileged code segment");
        const auto old_ss=regs_.segment(Ia32Segment::SS);
        const auto old_esp=regs_.gpr(4);
        if(new_cpl<old_cpl) {
            if(!tr_selector_) throw std::runtime_error("Privilege transition requires a loaded TR");
            const auto new_esp=ring0_stack_pointer();
            const auto new_ss=ring0_stack_segment();
            if(!protected_.load_segment(Ia32Segment::SS,new_ss,new_cpl)) throw std::runtime_error(protected_.last_error());
            regs_.set_gpr(4,new_esp);
            push32(old_ss); push32(old_esp);
        }
        push32(regs_.eflags()); push32(regs_.segment(Ia32Segment::CS)); push32(regs_.eip());
        if (!protected_.load_segment(Ia32Segment::CS,static_cast<std::uint16_t>((selector&~3U)|new_cpl),new_cpl)) throw std::runtime_error(protected_.last_error());
        if (target>protected_.cache(Ia32Segment::CS).limit) throw std::out_of_range("IDT handler exceeds CS limit");
        regs_.set_eip(target); if (gate_type==0x0EU) regs_.set_eflags(regs_.eflags()&~(1U<<9U));
        if (error_code.has_value()) push32(*error_code);
    }
    void execute_iret() {
        if (!protected_.enabled()) throw std::runtime_error("IA-32 IRET currently requires Protected Mode");
        const auto old_cpl=current_cpl();
        const auto new_eip=pop32(); const auto new_cs=static_cast<std::uint16_t>(pop32()); const auto new_flags=pop32();
        const auto new_cpl=static_cast<unsigned>(new_cs&3U);
        if(new_cpl<old_cpl) throw std::runtime_error("IRET cannot return to a more privileged level");
        if (!protected_.load_segment(Ia32Segment::CS,new_cs,new_cpl)) throw std::runtime_error(protected_.last_error());
        if (new_eip>protected_.cache(Ia32Segment::CS).limit) throw std::out_of_range("IRET target exceeds CS limit");
        regs_.set_eip(new_eip); regs_.set_eflags(new_flags);
        if(new_cpl>old_cpl) {
            const auto outer_esp=pop32();
            const auto outer_ss=static_cast<std::uint16_t>(pop32());
            if(!protected_.load_segment(Ia32Segment::SS,outer_ss,new_cpl)) throw std::runtime_error(protected_.last_error());
            regs_.set_gpr(4,outer_esp);
        }
    }
    bool effective_operand32() const noexcept { return protected_.enabled() && code_default32() ? !operand32_ : operand32_; }
    unsigned current_cpl() const noexcept { return regs_.segment(Ia32Segment::CS) & 3U; }
    bool code_default32() const noexcept { return protected_.cache(Ia32Segment::CS).valid && ((protected_.cache(Ia32Segment::CS).flags & 4U) != 0U); }
    void update_add_flags(std::uint32_t a, std::uint32_t b, std::uint32_t result) noexcept {
        auto f = regs_.eflags();
        f &= ~((1U<<0U)|(1U<<6U)|(1U<<7U)|(1U<<11U));
        if (result < a) f |= 1U;
        if (result == 0) f |= 1U<<6U;
        if (result & 0x80000000U) f |= 1U<<7U;
        if ((~(a^b) & (a^result) & 0x80000000U) != 0) f |= 1U<<11U;
        regs_.set_eflags(f);
    }

    Memory& memory_;
    Ia32RegisterFile regs_{};
    Ia32ProtectedMode protected_;
    Ia32Paging32 paging_;
    std::uint16_t tr_selector_ = 0;
    std::uint32_t tr_base_ = 0, tr_limit_ = 0;
    bool halted_ = false;
    bool operand32_ = false;
    std::string error_;
};

} // namespace ovmi
