// CipherGB_GBC — HodgkinsStudios
// Frontend-only ROM file/ZIP reader. Both portable hardware cores continue to
// consume ordinary, uncompressed cartridge byte arrays via their existing APIs.
#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace cipher {
struct RomFile {
    std::vector<uint8_t> bytes;
    std::string archive_entry; // empty for direct .gb/.gbc files
};
// Does not modify 'out' on failure. ZIPs must contain exactly one .gb/.gbc ROM
// (ignoring metadata/other files). No archive paths are written to disk.
bool read_rom_file(const std::string& path, RomFile& out, std::string& error);
} // namespace cipher
