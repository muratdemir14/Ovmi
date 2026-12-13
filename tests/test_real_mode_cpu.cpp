#include "ovmi/cpu/real_mode_cpu.hpp"
#include <cstdint>
#include <stdexcept>
void test_real_mode_mov_add_branch_hlt(){ovmi::Memory m(1024*1024);const std::uint8_t c[]={0xB8,0x28,0,0x05,2,0,0x3D,0x2A,0,0x74,3,0xB8,0,0,0xF4};for(std::size_t i=0;i<sizeof(c);++i)m.write8(0x7C00+i,c[i]);ovmi::RealModeCpu cpu(m);cpu.reset();cpu.run(32);if(cpu.state()!=ovmi::RealModeState::Halted||cpu.registers().ax!=42||!cpu.registers().zero)throw std::runtime_error("Real-mode MOV/ADD/CMP/JZ test failed");}
void test_real_mode_stack(){ovmi::Memory m(1024*1024);const std::uint8_t c[]={0xB8,0x34,0x12,0x50,0xB8,0,0,0x58,0xF4};for(std::size_t i=0;i<sizeof(c);++i)m.write8(0x7C00+i,c[i]);ovmi::RealModeCpu cpu(m);cpu.reset();cpu.run(16);if(cpu.state()!=ovmi::RealModeState::Halted||cpu.registers().ax!=0x1234||cpu.registers().sp!=0xFFFE)throw std::runtime_error("Real-mode PUSH/POP test failed");}
