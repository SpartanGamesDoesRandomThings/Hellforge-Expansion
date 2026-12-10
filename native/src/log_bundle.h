// Small ZIP32 writer for bounded, uncompressed local diagnostic files.
#pragma once
#include <cstdint>
#include <array>
#include <string>
#include <vector>

namespace logbundle {
struct File {std::string name, body;};
inline void word(std::string& out, uint32_t n, unsigned bytes){
    for(unsigned i=0;i<bytes;i++){out.push_back(static_cast<char>(n&255));n>>=8;}
}
// Table-driven CRC32 keeps periodic recovery archives cheaper to generate.
inline constexpr std::array<uint32_t,256> crcTable(){
    std::array<uint32_t,256> table{};
    for(unsigned n=0;n<256;++n){uint32_t v=n;
        for(int i=0;i<8;++i)v=(v>>1)^((v&1)?0xedb88320u:0u);
        table[n]=v;
    }
    return table;
}
inline uint32_t crc(const std::string& bytes){
    static constexpr auto table=crcTable();
    uint32_t result=~0u;
    for(unsigned char c:bytes)result=(result>>8)^table[(result^c)&255u];
    return ~result;
}
inline std::string archive(const std::vector<File>& files){
    std::string out, directory;
    size_t dataSize=22,dirSize=0;
    for(const auto& file:files){dataSize+=30+file.name.size()+file.body.size();dirSize+=46+file.name.size();}
    out.reserve(dataSize+dirSize);directory.reserve(dirSize);
    for(const auto& file:files){
        uint32_t offset=static_cast<uint32_t>(out.size());
        std::string header;
        word(header,20,2);word(header,0x800,2);word(header,0,2);
        word(header,0,2);word(header,33,2); // 1980-01-01
        word(header,crc(file.body),4);
        word(header,file.body.size(),4);word(header,file.body.size(),4);
        word(header,file.name.size(),2);word(header,0,2);
        word(out,0x04034b50,4);out+=header;out+=file.name;out+=file.body;
        word(directory,0x02014b50,4);word(directory,20,2);directory+=header;
        word(directory,0,2);word(directory,0,2);word(directory,0,2);
        word(directory,0,4);word(directory,offset,4);directory+=file.name;
    }
    uint32_t start=static_cast<uint32_t>(out.size());out+=directory;
    word(out,0x06054b50,4);word(out,0,4);word(out,files.size(),2);word(out,files.size(),2);
    word(out,directory.size(),4);word(out,start,4);word(out,0,2);
    return out;
}
}
