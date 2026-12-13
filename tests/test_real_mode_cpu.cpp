#include "ovmi/cpu/real_mode_cpu.hpp"
#include <cstdint>
#include <stdexcept>
void test_real_mode_mov_add_branch_hlt(){ovmi::Memory m(1024*1024);const std::uint8_t c[]={0xB8,0x28,0,0x05,2,0,0x3D,0x2A,0,0x74,3,0xB8,0,0,0xF4};for(std::size_t i=0;i<sizeof(c);++i)m.write8(0x7C00+i,c[i]);ovmi::RealModeCpu cpu(m);cpu.reset();cpu.run(32);if(cpu.state()!=ovmi::RealModeState::Halted||cpu.registers().ax!=42||!cpu.registers().zero)throw std::runtime_error("Real-mode MOV/ADD/CMP/JZ test failed");}
void test_real_mode_stack(){ovmi::Memory m(1024*1024);const std::uint8_t c[]={0xB8,0x34,0x12,0x50,0xB8,0,0,0x58,0xF4};for(std::size_t i=0;i<sizeof(c);++i)m.write8(0x7C00+i,c[i]);ovmi::RealModeCpu cpu(m);cpu.reset();cpu.run(16);if(cpu.state()!=ovmi::RealModeState::Halted||cpu.registers().ax!=0x1234||cpu.registers().sp!=0xFFFE)throw std::runtime_error("Real-mode PUSH/POP test failed");}

void test_real_mode_segments_and_rep_movsb(){
 ovmi::Memory m(1024*1024);const std::uint8_t c[]={0x31,0xC0,0x8E,0xD8,0x8E,0xC0,0xBE,0x00,0x80,0xBF,0x00,0x90,0xB9,0x03,0x00,0xF3,0xA4,0xF4};
 for(std::size_t i=0;i<sizeof(c);++i)m.write8(0x7C00+i,c[i]);
 m.write8(0x8000,0x41);m.write8(0x8001,0x42);m.write8(0x8002,0x43);
 ovmi::RealModeCpu cpu(m);cpu.reset();cpu.run(32);
 if(cpu.state()!=ovmi::RealModeState::Halted||m.read8(0x9000)!=0x41||m.read8(0x9001)!=0x42||m.read8(0x9002)!=0x43||cpu.registers().cx!=0)throw std::runtime_error("Real-mode segment/REP MOVSB test failed");
}

void test_real_mode_interrupt_vector_and_iret(){
 ovmi::Memory m(1024*1024);const std::uint8_t main_code[]={0xCD,0x10,0xF4};m.write8(0x7C00,main_code[0]);m.write8(0x7C01,main_code[1]);m.write8(0x7C02,main_code[2]);m.write8(0x40,0x00);m.write8(0x41,0x80);m.write8(0x42,0x00);m.write8(0x43,0x00);m.write8(0x8000,0xCF);
 ovmi::RealModeCpu cpu(m);cpu.reset();cpu.run(16);
 if(cpu.state()!=ovmi::RealModeState::Halted||cpu.registers().ip!=0x7C03||cpu.registers().sp!=0xFFFE)throw std::runtime_error("Real-mode INT/IRET test failed");
}

void test_real_mode_group1_immediate_and_moffs(){
 ovmi::Memory m(1024*1024);const std::uint8_t c[]={0xB8,0x10,0x00,0x83,0xC0,0x05,0xA3,0x00,0x90,0xA1,0x00,0x90,0x3D,0x15,0x00,0xF4};
 for(std::size_t i=0;i<sizeof(c);++i)m.write8(0x7C00+i,c[i]);
 ovmi::RealModeCpu cpu(m);cpu.reset();cpu.run(32);
 if(cpu.state()!=ovmi::RealModeState::Halted||cpu.registers().ax!=0x15||!cpu.registers().zero||m.read8(0x9000)!=0x15||m.read8(0x9001)!=0x00)throw std::runtime_error("Real-mode immediate group/moffs test failed");
}