// CipherGB_GBC — HodgkinsStudios
// Synthetic, self-contained ZIP ROM tests; no copyrighted cartridge data.
#include "RomArchive.hpp"
#include "cipher_core_api.h"
#include "cipher_gbc_core_api.h"
#include <zlib.h>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace {
using Bytes = std::vector<uint8_t>;
void w16(Bytes& v, uint16_t x) { v.push_back(uint8_t(x)); v.push_back(uint8_t(x >> 8)); }
void w32(Bytes& v, uint32_t x) { w16(v,uint16_t(x)); w16(v,uint16_t(x >> 16)); }
void require(bool ok, const std::string& test) { if (!ok) { std::cerr << "FAIL: " << test << '\n'; std::exit(1); } }
void write_file(const std::filesystem::path& name, const Bytes& bytes) {
    std::ofstream f(name,std::ios::binary);
    f.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    require(bool(f),"write fixture " + name.string());
}
Bytes cartridge(bool cgb) {
    Bytes b(32768,0);
    b[0x100]=0x00; // NOP, simple valid ROM-only fixture
    const std::string title=cgb?"CGBZIPTEST":"GBZIPTEST";
    for(size_t i=0;i<title.size();++i)b[0x134+i]=uint8_t(title[i]);
    b[0x143]=cgb?0xc0:0x00;
    b[0x147]=0x00; b[0x148]=0x00; b[0x149]=0x00;
    return b;
}
Bytes raw_deflate(const Bytes& input) {
    z_stream z{};
    require(deflateInit2(&z, Z_BEST_COMPRESSION, Z_DEFLATED, -MAX_WBITS, 8, Z_DEFAULT_STRATEGY)==Z_OK,"deflate init");
    Bytes output(deflateBound(&z,static_cast<uLong>(input.size())));
    z.next_in=const_cast<Bytef*>(input.data()); z.avail_in=static_cast<uInt>(input.size());
    z.next_out=output.data(); z.avail_out=static_cast<uInt>(output.size());
    int r=deflate(&z,Z_FINISH);
    require(r==Z_STREAM_END,"deflate fixture");
    output.resize(z.total_out); deflateEnd(&z); return output;
}
struct Item { std::string name; Bytes source; uint16_t method=0,flags=0; bool bad_crc=false; };
Bytes zip(const std::vector<Item>& entries) {
    Bytes file,central;
    for(const auto& e:entries) {
        const uint32_t offset=static_cast<uint32_t>(file.size());
        const Bytes packed=e.method==8?raw_deflate(e.source):e.source;
        const uint32_t crc=static_cast<uint32_t>(crc32(0L,e.source.data(),static_cast<uInt>(e.source.size())));
        const uint32_t cdcrc=e.bad_crc?(crc^1u):crc;
        w32(file,0x04034b50);w16(file,20);w16(file,e.flags);w16(file,e.method);
        w16(file,0);w16(file,0);w32(file,(e.flags&8)?0:crc);
        w32(file,(e.flags&8)?0:uint32_t(packed.size()));w32(file,(e.flags&8)?0:uint32_t(e.source.size()));
        w16(file,static_cast<uint16_t>(e.name.size()));w16(file,0);
        file.insert(file.end(),e.name.begin(),e.name.end());file.insert(file.end(),packed.begin(),packed.end());
        if(e.flags&8){w32(file,0x08074b50);w32(file,crc);w32(file,uint32_t(packed.size()));w32(file,uint32_t(e.source.size()));}
        w32(central,0x02014b50);w16(central,20);w16(central,20);w16(central,e.flags);w16(central,e.method);
        w16(central,0);w16(central,0);w32(central,cdcrc);
        w32(central,uint32_t(packed.size()));w32(central,uint32_t(e.source.size()));
        w16(central,static_cast<uint16_t>(e.name.size()));w16(central,0);w16(central,0);w16(central,0);w16(central,0);
        w32(central,0);w32(central,offset);
        central.insert(central.end(),e.name.begin(),e.name.end());
    }
    const auto dir_offset=static_cast<uint32_t>(file.size());
    file.insert(file.end(),central.begin(),central.end());
    w32(file,0x06054b50);w16(file,0);w16(file,0);
    w16(file,static_cast<uint16_t>(entries.size()));w16(file,static_cast<uint16_t>(entries.size()));
    w32(file,static_cast<uint32_t>(central.size()));w32(file,dir_offset);
    w16(file,7);const std::string comment="COMMENT";file.insert(file.end(),comment.begin(),comment.end());
    return file;
}
} // namespace
int main(){
    // mkdtemp is POSIX-only: create an isolated test directory portably.
    const auto base=std::filesystem::temp_directory_path();
    const auto nonce=std::chrono::steady_clock::now().time_since_epoch().count();
    std::filesystem::path root;
    bool created=false;
    for(int attempt=0;attempt<128 && !created;++attempt){
        root=base/("ciphergbzip-"+std::to_string(nonce)+"-"+std::to_string(attempt));
        std::error_code ec;
        created=std::filesystem::create_directory(root,ec);
        require(!ec || ec==std::errc::file_exists,"temporary directory");
    }
    require(created,"create isolated temporary test directory");
    auto gb=cartridge(false),gbc=cartridge(true);
    const auto raw=root/"cart.GB";
    write_file(raw,gb);
    cipher::RomFile loaded;
    std::string error;
    require(cipher::read_rom_file(raw.string(),loaded,error),"load raw GB");
    require(loaded.bytes==gb&&loaded.archive_entry.empty(),"raw ROM bytes unchanged");

    const auto stored=root/"store.zip";
    write_file(stored,zip({{"folder/readme.txt",{'R','O','M'},0,0,false},
                          {"folder/test.gb",gb,0,0,false}}));
    require(cipher::read_rom_file(stored.string(),loaded,error),"load stored ZIP: "+error);
    require(loaded.bytes==gb && loaded.archive_entry=="folder/test.gb","stored ROM and path");
    CipherCore* dmg=ciphergb_create();
    require(dmg&&ciphergb_load_rom(dmg,loaded.bytes.data(),loaded.bytes.size())==0,"stored GB loads in GB core");
    ciphergb_destroy(dmg);

    const auto deflated=root/"deflate.ZIP";
    write_file(deflated,zip({{"__MACOSX/._game.gbc",{'x'},0,0,false},
                            {"cgb/GAME.GbC",gbc,8,8,false}}));
    require(cipher::read_rom_file(deflated.string(),loaded,error),"load deflated data-descriptor ZIP: "+error);
    require(loaded.bytes==gbc && loaded.archive_entry=="cgb/GAME.GbC","deflate and entry selection");
    require((loaded.bytes[0x143]&0x80)!=0,"GBC core autodetection header");
    CipherCore* color=ciphergbc_create();
    require(color&&ciphergbc_load_rom(color,loaded.bytes.data(),loaded.bytes.size())==0,"deflated GBC loads in GBC core");
    ciphergbc_destroy(color);

    const auto corrupt=root/"badcrc.zip";
    write_file(corrupt,zip({{"bad.gb",gb,8,0,true}}));
    const Bytes previous=loaded.bytes;
    require(!cipher::read_rom_file(corrupt.string(),loaded,error) && error.find("CRC32")!=std::string::npos,"CRC corruption rejected");
    require(loaded.bytes==previous,"failure leaves selected game intact");

    const auto multiple=root/"multiple.zip";
    write_file(multiple,zip({{"first.gb",gb},{"second.gbc",gbc}}));
    require(!cipher::read_rom_file(multiple.string(),loaded,error) && error.find("multiple")!=std::string::npos,"ambiguous multi-ROM archive rejected");

    const auto no_rom=root/"none.zip";
    write_file(no_rom,zip({{"readme.txt",{'x'}}}));
    require(!cipher::read_rom_file(no_rom.string(),loaded,error) && error.find("no .gb")!=std::string::npos,"no-ROM archive rejected");

    const auto encrypted=root/"encrypted.zip";
    write_file(encrypted,zip({{"cipher.gb",gb,0,1,false}}));
    require(!cipher::read_rom_file(encrypted.string(),loaded,error) && error.find("Encrypted")!=std::string::npos,"encrypted archive rejected");

    const auto unsupported=root/"unsupported.zip";
    write_file(unsupported,zip({{"cipher.gb",gb,12,0,false}}));
    require(!cipher::read_rom_file(unsupported.string(),loaded,error) && error.find("method unsupported")!=std::string::npos,"unsupported compression rejected");

    const auto truncated=root/"truncated.zip";
    auto content=zip({{"test.gb",gb}}); content.resize(content.size()-12);
    write_file(truncated,content);
    require(!cipher::read_rom_file(truncated.string(),loaded,error),"truncated ZIP rejected");

    std::filesystem::remove_all(root);
    std::cout<<"ZIP ROM loader: raw, Store, Deflate, descriptors, CGB selection, CRC, ambiguity, safety: PASS\n";
}
