#include "../native-engine/web/eud_archive95.h"
#include "data_loading.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

static unsigned long long checks = 0;
static void check(bool value,const char* message) { ++checks; if(!value)throw std::runtime_error(message); }
template<typename F> static void rejects(F f,const char* message) {
    bool rejected=false;try{f();}catch(const std::exception&){rejected=true;}check(rejected,message);
}
int main(int argc,char**argv) { try {
    if(argc<3)return 2;
    uint8_t byte=77;uint32_t word=0;
    check(!eud_archive95::read_byte({},0x4fe544,byte)&&byte==77,"Empty archive claims memory");
    for(int argument=2;argument<argc;++argument) {
        bwgame::data_loading::mpq_file<> original(argv[argument]);
        std::ifstream input(argv[argument],std::ios::binary);
        std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(input)),{});
        const auto offset=original.mpq.archive_offset;
        auto blob=eud_archive95::build(bytes.data(),bytes.size(),offset);
        original.file.seek(17);
        check(eud_archive95::build_reader(original.file,offset)==blob,"Reader and raw-byte contexts differ");
        check(original.file.tell()==17,"Metadata capture changed archive reader position");
        auto v=eud_archive95::validate(blob);
        check(std::memcmp(v.header,bytes.data()+offset,32)==0,"Original MPQ header changed");
        check(v.hash_bytes==original.mpq.hash_table.size()*16,"Hash table size differs");
        check(v.block_bytes==original.mpq.block_table.size()*16,"Block table size differs");
        for(size_t i=0;i<original.mpq.hash_table.size();++i) {
            const auto& h=original.mpq.hash_table[i];const auto*p=v.hashes+i*16;
            check(eud_archive95::u32(p)==h.hash1,"Hash A differs from unchanged engine decoder");
            check(eud_archive95::u32(p+4)==h.hash2,"Hash B differs from unchanged engine decoder");
            const uint32_t rawIndex=eud_archive95::u32(p+12);
            check((rawIndex>=0xfffffffeu?rawIndex:rawIndex&0x0fffffffu)==h.block_index,"Classic masked hash index differs from parser");
        }
        for(size_t i=0;i<original.mpq.block_table.size();++i) {
            const auto& b=original.mpq.block_table[i];const auto*p=v.blocks+i*16;
            check(eud_archive95::u32(p)==b.data_offset,"Block file position differs");
            check(eud_archive95::u32(p+4)==b.compressed_size,"Block packed size differs");
            check(eud_archive95::u32(p+8)==b.size,"Block file size differs");
            check(eud_archive95::u32(p+12)==b.flags,"Block flags differ");
        }
        for(size_t i=0;i<v.hash_bytes;++i){byte=0;check(eud_archive95::read_byte(blob,eud_archive95::hash_base+i,byte)&&byte==v.hashes[i],"Virtual hash byte differs");}
        for(size_t i=0;i<v.block_bytes;++i){byte=0;check(eud_archive95::read_byte(blob,eud_archive95::block_base+i,byte)&&byte==v.blocks[i],"Virtual block byte differs");}
        for(const auto& scalar:std::array<std::pair<uint32_t,uint32_t>,5>{{
            {0x4fe544,0x15021a00},{0x1505adfc,eud_archive95::handle_base},
            {eud_archive95::handle_base+0x130,eud_archive95::header_base},
            {eud_archive95::handle_base+0x134,eud_archive95::block_base},
            {eud_archive95::handle_base+0x138,eud_archive95::hash_base}}})
            check(eud_archive95::read_dword(blob,scalar.first,word)&&word==scalar.second,"Virtual Storm indirection differs");
        for(uint32_t address:{0u,0xffffffffu,eud_archive95::handle_base,eud_archive95::header_base+32,
            eud_archive95::hash_base+uint32_t(v.hash_bytes),eud_archive95::block_base+uint32_t(v.block_bytes)})
            check(!eud_archive95::read_dword(blob,address,word),"Unmapped archive memory was exposed");
        check(!eud_archive95::contains(blob,eud_archive95::hash_base,v.hash_bytes+1),"Hash overrun accepted");
        check(!eud_archive95::contains(blob,0xfffffffeu,4),"Wrapped address span accepted");
        auto bad=blob;bad.push_back(0);rejects([&]{eud_archive95::validate(bad);},"Trailing context bytes accepted");
        bad=blob;bad[20]=1;rejects([&]{eud_archive95::validate(bad);},"Unknown context flags accepted");
        bad=blob;eud_archive95::put32(bad.data()+12,0x0fffffffu);rejects([&]{eud_archive95::validate(bad);},"Oversized context count accepted");
        bad=blob;bad[32]=0;rejects([&]{eud_archive95::validate(bad);},"Wrong archive header accepted");
        rejects([&]{eud_archive95::build(bytes.data(),offset+31,offset);},"Truncated archive header accepted");
        auto corrupt=bytes;eud_archive95::put32(corrupt.data()+offset+20,uint32_t(bytes.size()+1024-offset));
        rejects([&]{eud_archive95::build(corrupt.data(),corrupt.size(),offset);},"Truncated original table accepted");
        std::ofstream out(std::string(argv[1])+"/archive-"+std::to_string(argument-2)+".bin",std::ios::binary);
        out.write(reinterpret_cast<const char*>(blob.data()),blob.size());check(bool(out),"Cannot write validation context");
        std::cout<<"ARCHIVE "<<argument-2<<" bytes="<<blob.size()<<" hashes="<<v.hash_bytes/16<<" blocks="<<v.block_bytes/16<<" offset="<<offset<<"\n";
    }
    std::cout<<"PASS "<<checks<<" original archive/table/virtual-address/bounds checks\n";
    return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
