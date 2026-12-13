#include "ovmi/cpu/ia32_paging.hpp"
#include <stdexcept>
void test_ia32_paging32_translation_and_ad_bits(){
 ovmi::Memory m(0x10000); ovmi::Ia32Paging32 p(m);
 p.set_cr3(0x1000); m.write32(0x1000,0x2007); m.write32(0x2004,0x3007);
 p.set_enabled(true);
 const auto physical=p.translate(0x00401234U,false,true);
 if(physical!=0x3234U)throw std::runtime_error("32-bit paging translation failed");
 if(!(m.read32(0x1000)&0x20U)||!(m.read32(0x2004)&0x20U))throw std::runtime_error("Paging accessed bits were not set");
 p.translate(0x00401234U,true,true);
 if(!(m.read32(0x2004)&0x40U))throw std::runtime_error("Paging dirty bit was not set");
}
void test_ia32_paging32_user_supervisor_fault_and_cr2(){
 ovmi::Memory m(0x10000); ovmi::Ia32Paging32 p(m);
 p.set_cr3(0x1000); m.write32(0x1000,0x2003); m.write32(0x2000,0x3003); p.set_enabled(true);
 try{(void)p.translate(0x1000,false,true);throw std::runtime_error("User access to supervisor page was allowed");}
 catch(const ovmi::Ia32PageFault& f){if(f.linear_address!=0x1000||f.error_code!=5||p.cr2()!=0x1000)throw std::runtime_error("Incorrect user page-fault state");}
}
void test_ia32_paging32_write_protect(){
 ovmi::Memory m(0x10000); ovmi::Ia32Paging32 p(m);
 p.set_cr3(0x1000); m.write32(0x1000,0x2003); m.write32(0x2000,0x3005); p.set_enabled(true); p.set_write_protect(true);
 try{(void)p.translate(0,false,true);throw std::runtime_error("Write to read-only page was allowed");}
 catch(const ovmi::Ia32PageFault& f){if(f.error_code!=7)throw std::runtime_error("Incorrect write page-fault code");}
}
