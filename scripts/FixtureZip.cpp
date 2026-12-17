#include "FixtureZip.hpp"
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <zlib.h>

namespace {
constexpr unsigned byteBits = 8;
constexpr unsigned byteMask = 0xff;
constexpr unsigned wordBytes = 2;
constexpr unsigned dwordBytes = 4;
constexpr unsigned zipVersion = 20;
constexpr unsigned utf8Flag = 0x800;
constexpr unsigned storedMethod = 0;
constexpr unsigned deflateMethod = 8;
constexpr unsigned localSignature = 0x04034b50;
constexpr unsigned centralSignature = 0x02014b50;
constexpr unsigned endSignature = 0x06054b50;
constexpr unsigned zero = 0;
constexpr unsigned date = 0x21;
constexpr int memoryLevel = 8;

void little(std::string& buffer, std::uint32_t value, unsigned count) {
    for (unsigned index = zero; index < count; ++index) {
        buffer.push_back(static_cast<char>((value >> (index * byteBits)) & byteMask));
    }
}

void word(std::string& buffer, unsigned value) { little(buffer, value, wordBytes); }
void dword(std::string& buffer, unsigned value) { little(buffer, value, dwordBytes); }

std::string deflated(const std::string& content) {
    z_stream stream{};
    const auto init = deflateInit2(&stream, Z_DEFAULT_COMPRESSION, Z_DEFLATED,
                                   -MAX_WBITS, memoryLevel, Z_DEFAULT_STRATEGY);
    if (init != Z_OK) throw std::runtime_error("Cannot initialize fixture compression");
    std::string result(deflateBound(&stream, content.size()), '\0');
    stream.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(content.data()));
    stream.avail_in = static_cast<uInt>(content.size());
    stream.next_out = reinterpret_cast<Bytef*>(result.data());
    stream.avail_out = static_cast<uInt>(result.size());
    const auto status = deflate(&stream, Z_FINISH);
    result.resize(stream.total_out);
    deflateEnd(&stream);
    if (status != Z_STREAM_END) throw std::runtime_error("Cannot compress fixture");
    return result;
}

struct Member {
    std::string name;
    std::string payload;
    unsigned checksum;
    unsigned originalSize;
    unsigned method;
    unsigned offset;
};

Member makeMember(const std::string& name, const std::string& data, Compression compression,
                  unsigned offset) {
    const auto checksum = crc32(zero, reinterpret_cast<const Bytef*>(data.data()), data.size());
    const bool packed = compression == Compression::Deflated;
    return {name, packed ? deflated(data) : data, static_cast<unsigned>(checksum),
            static_cast<unsigned>(data.size()), packed ? deflateMethod : storedMethod, offset};
}

void commonHeader(std::string& buffer, const Member& member) {
    word(buffer, zipVersion);
    word(buffer, utf8Flag);
    word(buffer, member.method);
    word(buffer, zero);
    word(buffer, date);
    dword(buffer, member.checksum);
    dword(buffer, member.payload.size());
    dword(buffer, member.originalSize);
    word(buffer, member.name.size());
    word(buffer, zero);
}

void localHeader(std::string& buffer, const Member& member) {
    dword(buffer, localSignature);
    commonHeader(buffer, member);
    buffer += member.name;
    buffer += member.payload;
}

void centralHeader(std::string& buffer, const Member& member) {
    dword(buffer, centralSignature);
    word(buffer, zipVersion);
    commonHeader(buffer, member);
    word(buffer, zero);
    word(buffer, zero);
    word(buffer, zero);
    dword(buffer, zero);
    dword(buffer, member.offset);
    buffer += member.name;
}

void endHeader(std::string& buffer, unsigned count, unsigned centralSize, unsigned centralOffset) {
    dword(buffer, endSignature);
    word(buffer, zero);
    word(buffer, zero);
    word(buffer, count);
    word(buffer, count);
    dword(buffer, centralSize);
    dword(buffer, centralOffset);
    word(buffer, zero);
}
}

void writeFixture(const std::filesystem::path& path, const FixtureFiles& files, Compression compression) {
    std::string archive;
    std::string central;
    for (const auto& [name, content] : files) {
        const auto member = makeMember(name, content, compression, archive.size());
        localHeader(archive, member);
        centralHeader(central, member);
    }
    const auto offset = archive.size();
    archive += central;
    endHeader(archive, files.size(), central.size(), offset);
    std::ofstream output(path, std::ios::binary);
    output.write(archive.data(), static_cast<std::streamsize>(archive.size()));
    if (!output) throw std::runtime_error("Cannot write fixture archive");
}
