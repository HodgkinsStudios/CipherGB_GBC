// CipherGB_GBC — HodgkinsStudios
#include "RomArchive.hpp"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <filesystem>
#include <limits>
#include <utility>
#include <zlib.h>

namespace cipher {
namespace {
constexpr uint64_t kMaxRom = 64ull * 1024 * 1024;
constexpr uint64_t kMaxZip = 256ull * 1024 * 1024;
constexpr uint32_t kCentralHeader = 0x02014b50u;
constexpr uint32_t kLocalHeader = 0x04034b50u;
constexpr uint32_t kEndOfCentral = 0x06054b50u;

uint16_t u16(const uint8_t* p) { return uint16_t(p[0]) | (uint16_t(p[1]) << 8); }
uint32_t u32(const uint8_t* p) { return uint32_t(u16(p)) | (uint32_t(u16(p + 2)) << 16); }

bool ends_with_ci(const std::string& s, const char* suffix) {
    const size_t n = std::char_traits<char>::length(suffix);
    if (s.size() < n) return false;
    for (size_t i = 0; i < n; ++i) {
        if (std::tolower(static_cast<unsigned char>(s[s.size() - n + i])) !=
            std::tolower(static_cast<unsigned char>(suffix[i]))) return false;
    }
    return true;
}
bool rom_entry(const std::string& name) {
    if (name.empty() || name.back() == '/' || name.back() == '\\') return false;
    if (name.rfind("__MACOSX/", 0) == 0) return false;
    const size_t slash = name.find_last_of("/\\");
    const std::string basename = name.substr(slash == std::string::npos ? 0 : slash + 1);
    if (basename.rfind("._", 0) == 0) return false;
    return ends_with_ci(basename, ".gb") || ends_with_ci(basename, ".gbc");
}
bool read_at(std::ifstream& f, uint64_t offset, uint8_t* dest, size_t size, uint64_t file_size) {
    if (offset > file_size || size > file_size - offset ||
        offset > uint64_t(std::numeric_limits<std::streamoff>::max())) return false;
    f.clear();
    f.seekg(static_cast<std::streamoff>(offset));
    return bool(f.read(reinterpret_cast<char*>(dest), static_cast<std::streamsize>(size)));
}
struct Entry {
    std::string name;
    uint16_t method = 0;
    uint16_t flags = 0;
    uint32_t crc = 0, packed = 0, unpacked = 0, local_offset = 0;
};

bool load_zip(std::ifstream& f, uint64_t file_size, RomFile& out, std::string& error) {
    // The EOCD record may have a 64 KiB comment. Search backward and ensure
    // candidate records actually end at EOF, rather than matching ZIP bytes
    // within the archive payload or its comment.
    const size_t tail_size = static_cast<size_t>(std::min<uint64_t>(file_size, 22u + 65535u));
    std::vector<uint8_t> tail(tail_size);
    if (tail_size < 22 || !read_at(f, file_size - tail_size, tail.data(), tail.size(), file_size)) {
        error = "Invalid ZIP: missing end-of-central-directory record"; return false;
    }
    size_t end = tail.size();
    for (size_t i = tail.size() - 22;; --i) {
        if (u32(tail.data() + i) == kEndOfCentral &&
            uint64_t(i) + 22u + u16(tail.data() + i + 20) == tail.size()) { end = i; break; }
        if (!i) break;
    }
    if (end == tail.size()) { error = "Invalid ZIP: central directory not found"; return false; }
    const uint8_t* e = tail.data() + end;
    if (u16(e + 4) || u16(e + 6) || u16(e + 8) != u16(e + 10)) {
        error = "Multi-volume ZIP archives are not supported"; return false;
    }
    const uint32_t dir_bytes = u32(e + 12), dir_offset = u32(e + 16);
    const uint16_t entry_count = u16(e + 10);
    if (entry_count == 0xffff || dir_offset == 0xffffffffu || dir_bytes == 0xffffffffu) {
        error = "ZIP64 archives are not supported"; return false;
    }
    const uint64_t end_offset = file_size - tail_size + end;
    if (uint64_t(dir_offset) + dir_bytes > end_offset || entry_count > 16384) {
        error = "Invalid ZIP: central directory outside archive"; return false;
    }
    // Only the central directory is parsed; never extract to arbitrary paths.
    std::vector<uint8_t> dir(dir_bytes);
    if (!read_at(f, dir_offset, dir.data(), dir.size(), file_size)) {
        error = "Cannot read ZIP central directory"; return false;
    }
    Entry selected;
    bool found = false;
    size_t pos = 0;
    for (unsigned i = 0; i < entry_count; ++i) {
        if (dir.size() - pos < 46 || u32(dir.data() + pos) != kCentralHeader) {
            error = "Invalid ZIP: malformed central directory entry"; return false;
        }
        const uint8_t* p = dir.data() + pos;
        const uint16_t name_len = u16(p + 28), extra_len = u16(p + 30), comment_len = u16(p + 32);
        const uint64_t length = 46ull + name_len + extra_len + comment_len;
        if (length > dir.size() - pos) { error = "Invalid ZIP: truncated entry"; return false; }
        std::string name(reinterpret_cast<const char*>(p + 46), name_len);
        if (rom_entry(name)) {
            if (found) {
                error = "ZIP contains multiple GB/GBC ROMs; use an archive with one ROM";
                return false;
            }
            selected.name = std::move(name);
            selected.flags = u16(p + 8);
            selected.method = u16(p + 10);
            selected.crc = u32(p + 16);
            selected.packed = u32(p + 20);
            selected.unpacked = u32(p + 24);
            selected.local_offset = u32(p + 42);
            found = true;
        }
        pos += static_cast<size_t>(length);
    }
    if (pos != dir.size()) { error = "Invalid ZIP: directory size mismatch"; return false; }
    if (!found) { error = "ZIP contains no .gb or .gbc ROM"; return false; }
    if (selected.flags & 1) { error = "Encrypted ZIP entries are not supported"; return false; }
    if (selected.method != 0 && selected.method != 8) {
        error = "ZIP compression method unsupported (only Store/Deflate)"; return false;
    }
    if (selected.unpacked < 0x150 || selected.unpacked > kMaxRom || selected.packed > kMaxRom) {
        error = "ZIP ROM exceeds supported size (64 MiB maximum) or is too small"; return false;
    }
    uint8_t local[30]{};
    if (!read_at(f, selected.local_offset, local, sizeof(local), file_size) ||
        u32(local) != kLocalHeader || u16(local + 8) != selected.method ||
        (u16(local + 6) & 1) != (selected.flags & 1)) {
        error = "Invalid ZIP: local file header does not match directory"; return false;
    }
    const uint64_t data_offset = uint64_t(selected.local_offset) + 30u +
        u16(local + 26) + u16(local + 28);
    std::vector<uint8_t> compressed(selected.packed);
    if (!read_at(f, data_offset, compressed.data(), compressed.size(), file_size)) {
        error = "Invalid ZIP: truncated ROM data"; return false;
    }
    std::vector<uint8_t> decompressed;
    if (selected.method == 0) {
        if (selected.packed != selected.unpacked) {
            error = "Invalid ZIP: stored ROM size mismatch"; return false;
        }
        decompressed = std::move(compressed);
    } else {
        decompressed.resize(selected.unpacked);
        z_stream stream{};
        stream.next_in = compressed.data();
        stream.avail_in = static_cast<uInt>(compressed.size());
        stream.next_out = decompressed.data();
        stream.avail_out = static_cast<uInt>(decompressed.size());
        if (inflateInit2(&stream, -MAX_WBITS) != Z_OK) {
            error = "Could not initialize ZIP decompressor"; return false;
        }
        const int result = inflate(&stream, Z_FINISH);
        const bool good = result == Z_STREAM_END && stream.total_out == selected.unpacked &&
            stream.total_in == selected.packed;
        inflateEnd(&stream);
        if (!good) { error = "Invalid or incomplete ZIP Deflate data"; return false; }
    }
    uLong checksum = crc32(0L, Z_NULL, 0);
    checksum = crc32(checksum, decompressed.data(), static_cast<uInt>(decompressed.size()));
    if (uint32_t(checksum) != selected.crc) {
        error = "ZIP ROM CRC32 checksum mismatch"; return false;
    }
    RomFile candidate;
    candidate.bytes = std::move(decompressed);
    candidate.archive_entry = selected.name;
    out = std::move(candidate);
    return true;
}
} // namespace

bool read_rom_file(const std::string& path, RomFile& out, std::string& error) {
    error.clear();
    std::ifstream f(std::filesystem::u8path(path), std::ios::binary | std::ios::ate);
    if (!f) { error = "Could not open ROM file"; return false; }
    const auto length = f.tellg();
    if (length < 0) { error = "Could not determine ROM file size"; return false; }
    const uint64_t bytes = static_cast<uint64_t>(length);
    if (ends_with_ci(path, ".zip")) {
        if (bytes > kMaxZip) { error = "ZIP archive exceeds 256 MiB limit"; return false; }
        return load_zip(f, bytes, out, error);
    }
    if (bytes < 0x150 || bytes > kMaxRom) {
        error = "Invalid ROM size (maximum 64 MiB)"; return false;
    }
    RomFile candidate;
    candidate.bytes.resize(static_cast<size_t>(bytes));
    if (!read_at(f, 0, candidate.bytes.data(), candidate.bytes.size(), bytes)) {
        error = "ROM read failed"; return false;
    }
    out = std::move(candidate);
    return true;
}
} // namespace cipher
