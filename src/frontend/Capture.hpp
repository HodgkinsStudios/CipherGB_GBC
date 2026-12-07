// PNG and AVI capture adapted from CipherSMS DesktopUi.hpp, MIT, Jacob Hodgkins 2026.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>
namespace cipher::capture {
void appendU32BE(std::vector<unsigned char>& out, uint32_t v) {
    out.push_back(static_cast<unsigned char>(v >> 24));
    out.push_back(static_cast<unsigned char>(v >> 16));
    out.push_back(static_cast<unsigned char>(v >> 8));
    out.push_back(static_cast<unsigned char>(v));
}

uint32_t readU32LE(const unsigned char* p) {
    return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}

uint32_t readU32BE(const unsigned char* p) {
    return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | uint32_t(p[3]);
}

uint32_t crc32(const void* bytes, size_t size) {
    const unsigned char* p = static_cast<const unsigned char*>(bytes);
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < size; ++i) {
        crc ^= p[i];
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

uint32_t adler32(const std::vector<unsigned char>& data) {
    uint32_t a = 1, b = 0;
    for (size_t i = 0; i < data.size(); ++i) {
        a = (a + data[i]) % 65521u;
        b = (b + a) % 65521u;
    }
    return (b << 16) | a;
}

void pngChunk(std::vector<unsigned char>& png, const char type[4], const std::vector<unsigned char>& payload) {
    appendU32BE(png, static_cast<uint32_t>(payload.size()));
    size_t crcStart = png.size();
    png.insert(png.end(), type, type + 4);
    png.insert(png.end(), payload.begin(), payload.end());
    uint32_t sum = crc32(&png[crcStart], 4 + payload.size());
    appendU32BE(png, sum);
}

bool writePng(const std::string& path, const uint32_t* argb, int width, int height) {
    if (!argb || width <= 0 || height <= 0) return false;
    std::vector<unsigned char> raw;
    raw.reserve(static_cast<size_t>(height) * (1u + static_cast<size_t>(width) * 3u));
    for (int y = 0; y < height; ++y) {
        raw.push_back(0);
        for (int x = 0; x < width; ++x) {
            uint32_t c = argb[y * width + x];
            raw.push_back(static_cast<unsigned char>(c >> 16));
            raw.push_back(static_cast<unsigned char>(c >> 8));
            raw.push_back(static_cast<unsigned char>(c));
        }
    }

    std::vector<unsigned char> z;
    z.push_back(0x78); z.push_back(0x01);
    size_t pos = 0;
    while (pos < raw.size()) {
        size_t amount = std::min<size_t>(65535, raw.size() - pos);
        bool finalBlock = pos + amount == raw.size();
        z.push_back(finalBlock ? 1 : 0);
        uint16_t len = static_cast<uint16_t>(amount);
        uint16_t nlen = static_cast<uint16_t>(~len);
        z.push_back(static_cast<unsigned char>(len)); z.push_back(static_cast<unsigned char>(len >> 8));
        z.push_back(static_cast<unsigned char>(nlen)); z.push_back(static_cast<unsigned char>(nlen >> 8));
        z.insert(z.end(), raw.begin() + pos, raw.begin() + pos + amount);
        pos += amount;
    }
    appendU32BE(z, adler32(raw));

    std::vector<unsigned char> png;
    const unsigned char signature[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
    png.insert(png.end(), signature, signature + 8);
    std::vector<unsigned char> ihdr;
    appendU32BE(ihdr, static_cast<uint32_t>(width));
    appendU32BE(ihdr, static_cast<uint32_t>(height));
    ihdr.push_back(8); ihdr.push_back(2); ihdr.push_back(0); ihdr.push_back(0); ihdr.push_back(0);
    pngChunk(png, "IHDR", ihdr);
    pngChunk(png, "IDAT", z);
    pngChunk(png, "IEND", std::vector<unsigned char>());
    std::ofstream f(path,std::ios::binary|std::ios::trunc); f.write(reinterpret_cast<const char*>(png.data()),png.size()); f.close(); return bool(f);
}

struct AviIndexEntry { char id[4]; uint32_t flags, offset, size; };

class AviWriter {
public:
    AviWriter() : width(0), height(0), fps(60), scale(1), sampleRate(44100), frameCount(0), audioSamples(0),
        riffSizePos(0), hdrlSizePos(0), moviListSizePos(0), moviStart(0), avihFramesPos(0),
        strhVidLenPos(0), strhAudLenPos(0), openFlag(false) {}
    ~AviWriter() { close(); }

    bool open(const std::string& path, int w, int h, int f, int rate, int timeScale=1) {
        close(); width = w; height = h; fps = f; scale=timeScale; sampleRate = rate;
        frameCount = audioSamples = 0; index.clear();
        out.open(path.c_str(), std::ios::binary | std::ios::trunc);
        if (!out) return false;
        writeHeaders(); openFlag = true; if(!out.good()){close();return false;} return true;
    }
    bool isOpen() const { return openFlag; }
    bool healthy() { return out.good() && tell() >= 0 && tell() < 1900000000L; }
    void addFrame(const uint32_t* pixels) {
        if (!openFlag || !pixels) return;
        std::vector<unsigned char> frame(static_cast<size_t>(width) * height * 4u);
        for (int y = 0; y < height; ++y)
            std::memcpy(&frame[static_cast<size_t>(y) * width * 4u], pixels + (height - 1 - y) * width, static_cast<size_t>(width) * 4u);
        long start = tell(); fourcc("00db"); u32(frame.size());
        out.write(reinterpret_cast<const char*>(&frame[0]), frame.size()); pad();
        addIndex("00db", 0x10, static_cast<uint32_t>(start - moviStart), frame.size()); ++frameCount;
    }
    void addAudio(const int16_t* pcm, int count) {
        if (!openFlag || !pcm || count <= 0) return;
        uint32_t bytes = static_cast<uint32_t>(count * 2);
        long start = tell(); fourcc("01wb"); u32(bytes);
        out.write(reinterpret_cast<const char*>(pcm), bytes); pad();
        addIndex("01wb", 0, static_cast<uint32_t>(start - moviStart), bytes); audioSamples += count;
    }
    bool close() {
        if (!openFlag) { if (out.is_open()) out.close(); return true; }
        long afterMovi = tell(); seek(moviListSizePos); u32(afterMovi - moviListSizePos - 4); seek(afterMovi);
        fourcc("idx1"); u32(index.size() * 16u);
        for (size_t i = 0; i < index.size(); ++i) {
            out.write(index[i].id, 4); u32(index[i].flags); u32(index[i].offset); u32(index[i].size);
        }
        long end = tell(); seek(avihFramesPos); u32(frameCount); seek(strhVidLenPos); u32(frameCount);
        seek(strhAudLenPos); u32(audioSamples); seek(riffSizePos); u32(end - 8); seek(end);
        out.close(); openFlag = false; return bool(out);
    }
private:
    int width, height, fps, scale, sampleRate, frameCount, audioSamples;
    std::ofstream out; std::vector<AviIndexEntry> index;
    long riffSizePos, hdrlSizePos, moviListSizePos, moviStart, avihFramesPos, strhVidLenPos, strhAudLenPos;
    bool openFlag;
    long tell() { return static_cast<long>(out.tellp()); }
    void seek(long p) { out.seekp(p, std::ios::beg); }
    void fourcc(const char* s) { out.write(s, 4); }
    void u16(uint16_t v) { char b[2] = { char(v), char(v >> 8) }; out.write(b, 2); }
    void u32(uint32_t v) { char b[4] = { char(v), char(v >> 8), char(v >> 16), char(v >> 24) }; out.write(b, 4); }
    void s32(int32_t v) { u32(static_cast<uint32_t>(v)); }
    void pad() { if (tell() & 1) { char z = 0; out.write(&z, 1); } }
    void addIndex(const char* id, uint32_t flags, uint32_t offset, uint32_t size) {
        AviIndexEntry e; std::memcpy(e.id, id, 4); e.flags = flags; e.offset = offset; e.size = size; index.push_back(e);
    }
    void writeHeaders() {
        fourcc("RIFF"); riffSizePos = tell(); u32(0); fourcc("AVI ");
        fourcc("LIST"); hdrlSizePos = tell(); u32(0); fourcc("hdrl");
        fourcc("avih"); u32(56); u32(uint32_t(1000000ull*scale/fps)); u32(uint32_t(uint64_t(width)*height*4*fps/scale)); u32(0); u32(0x10);
        avihFramesPos = tell(); u32(0); u32(0); u32(2); u32(width * height * 4); u32(width); u32(height);
        u32(0); u32(0); u32(0); u32(0);
        fourcc("LIST"); long vidSize = tell(); u32(0); fourcc("strl"); fourcc("strh"); u32(56);
        fourcc("vids"); fourcc("DIB "); u32(0); u16(0); u16(0); u32(0); u32(scale); u32(fps); u32(0);
        strhVidLenPos = tell(); u32(0); u32(width * height * 4); u32(0xFFFFFFFFu); u32(0);
        u16(0); u16(0); u16(width); u16(height); fourcc("strf"); u32(40); u32(40); s32(width); s32(height);
        u16(1); u16(32); u32(0); u32(width * height * 4); s32(0); s32(0); u32(0); u32(0);
        long afterVid = tell(); seek(vidSize); u32(afterVid - vidSize - 4); seek(afterVid);
        fourcc("LIST"); long audSize = tell(); u32(0); fourcc("strl"); fourcc("strh"); u32(56);
        fourcc("auds"); u32(0); u32(0); u16(0); u16(0); u32(0); u32(1); u32(sampleRate); u32(0);
        strhAudLenPos = tell(); u32(0); u32(2048); u32(0xFFFFFFFFu); u32(2);
        u16(0); u16(0); u16(0); u16(0); fourcc("strf"); u32(16); u16(1); u16(1); u32(sampleRate);
        u32(sampleRate * 2); u16(2); u16(16); long afterAud = tell(); seek(audSize); u32(afterAud - audSize - 4); seek(afterAud);
        long afterHdrl = tell(); seek(hdrlSizePos); u32(afterHdrl - hdrlSizePos - 4); seek(afterHdrl);
        fourcc("LIST"); moviListSizePos = tell(); u32(0); fourcc("movi"); moviStart = tell();
    }
};


}
