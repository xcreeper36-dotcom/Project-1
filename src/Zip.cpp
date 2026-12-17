#include "Zip.hpp"
#include <zlib.h>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <limits>
#include <stdexcept>

namespace {
using Bytes = std::vector<unsigned char>;
using Index = std::size_t;
constexpr Index zero = 0;
constexpr Index byteBits = 8;
constexpr Index wordBytes = 2;
constexpr Index dwordBytes = 4;
constexpr Index mib = 1024 * 1024;
constexpr Index maxArchive = 64 * mib;
constexpr Index maxFile = 16 * mib;
constexpr Index maxTotal = 64 * mib;
constexpr Index endSize = 22;
constexpr Index maxComment = 65535;
constexpr Index centralSize = 46;
constexpr Index localSize = 30;
constexpr Index endDisk = 4;
constexpr Index endCentralDisk = 6;
constexpr Index endDiskCount = 8;
constexpr Index endTotalCount = 10;
constexpr Index endCentralSize = 12;
constexpr Index endCentralOffset = 16;
constexpr Index endCommentSize = 20;
constexpr Index centralFlags = 8;
constexpr Index centralMethod = 10;
constexpr Index centralCrc = 16;
constexpr Index centralCompressed = 20;
constexpr Index centralUncompressed = 24;
constexpr Index centralNameSize = 28;
constexpr Index centralExtraSize = 30;
constexpr Index centralCommentSize = 32;
constexpr Index centralLocalOffset = 42;
constexpr Index localMethod = 8;
constexpr Index localNameSize = 26;
constexpr Index localExtraSize = 28;
constexpr Index minimumBuffer = 1;
constexpr std::uint32_t endSignature = 0x06054b50;
constexpr std::uint32_t centralSignature = 0x02014b50;
constexpr std::uint32_t localSignature = 0x04034b50;
constexpr unsigned stored = 0;
constexpr unsigned deflate = 8;
constexpr unsigned encrypted = 1;
constexpr unsigned zip64Count = 0xffff;
constexpr unsigned zip64Value = 0xffffffff;

void require(bool valid, const char* message) {
    if (!valid) throw std::runtime_error(message);
}

void bounds(const Bytes& data, Index pos, Index length) {
    require(pos <= data.size() && length <= data.size() - pos, "Truncated ZIP");
}

std::uint32_t little(const Bytes& data, Index pos, Index count) {
    bounds(data, pos, count);
    std::uint32_t result = zero;
    for (Index i = zero; i < count; ++i) {
        result |= std::uint32_t(data[pos + i]) << (i * byteBits);
    }
    return result;
}

unsigned word(const Bytes& data, Index pos) { return little(data, pos, wordBytes); }
unsigned dword(const Bytes& data, Index pos) { return little(data, pos, dwordBytes); }

Bytes readFile(const std::string& path) {
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    require(bool(input), "Cannot open VFS archive");
    const auto size = input.tellg();
    require(size >= std::streamoff(zero) && size <= std::streamoff(maxArchive), "ZIP too large");
    input.seekg(zero);
    return Bytes(std::istreambuf_iterator<char>(input), {});
}

Index findEnd(const Bytes& data) {
    require(data.size() >= endSize, "Invalid ZIP: missing end record");
    Index start = data.size() - endSize;
    Index limit = start > maxComment ? start - maxComment : zero;
    for (Index pos = start;; --pos) {
        if (dword(data, pos) == endSignature && pos + endSize + word(data, pos + endCommentSize) == data.size()) {
            return pos;
        }
        if (pos == limit) break;
    }
    throw std::runtime_error("Invalid ZIP: missing end record");
}

struct Directory {
    Index offset;
    Index size;
    unsigned count;
};

Directory directory(const Bytes& data) {
    auto end = findEnd(data);
    require(word(data, end + endDisk) == zero && word(data, end + endCentralDisk) == zero,
            "Multi-disk ZIP unsupported");
    auto count = word(data, end + endTotalCount);
    require(word(data, end + endDiskCount) == count && count != zip64Count, "ZIP64 or split ZIP unsupported");
    Directory result{dword(data, end + endCentralOffset), dword(data, end + endCentralSize), count};
    require(result.offset != zip64Value && result.size != zip64Value, "ZIP64 unsupported");
    bounds(data, result.offset, result.size);
    require(result.offset + result.size <= end, "Invalid central directory");
    return result;
}

struct Member {
    unsigned flags;
    unsigned method;
    unsigned crc;
    Index compressed;
    Index size;
    Index offset;
    std::string name;
};

Member readMember(const Bytes& data, Index& pos) {
    bounds(data, pos, centralSize);
    require(dword(data, pos) == centralSignature, "Invalid central header");
    const auto nameSize = word(data, pos + centralNameSize);
    const auto extra = word(data, pos + centralExtraSize);
    const auto comment = word(data, pos + centralCommentSize);
    bounds(data, pos + centralSize, nameSize + extra + comment);
    Member member{word(data, pos + centralFlags), word(data, pos + centralMethod),
                  dword(data, pos + centralCrc),
                  dword(data, pos + centralCompressed), dword(data, pos + centralUncompressed),
                  dword(data, pos + centralLocalOffset),
                  std::string(data.begin() + pos + centralSize, data.begin() + pos + centralSize + nameSize)};
    require(member.size <= maxFile && member.offset != zip64Value, "ZIP member limit exceeded");
    require(!(member.flags & encrypted), "Encrypted ZIP unsupported");
    require(member.name.find('\0') == std::string::npos, "Invalid ZIP name");
    pos += centralSize + nameSize + extra + comment;
    return member;
}

Index payload(const Bytes& data, const Member& member) {
    const auto pos = member.offset;
    bounds(data, pos, localSize);
    require(dword(data, pos) == localSignature, "Invalid local header");
    require(word(data, pos + localMethod) == member.method, "ZIP method mismatch");
    const Index start = pos + localSize + word(data, pos + localNameSize) + word(data, pos + localExtraSize);
    bounds(data, start, member.compressed);
    return start;
}

std::string inflateMember(const Bytes& data, Index start, const Member& member) {
    std::string out(member.size ? member.size : minimumBuffer, '\0');
    z_stream stream{};
    stream.next_in = const_cast<Bytef*>(data.data() + start);
    stream.avail_in = static_cast<uInt>(member.compressed);
    stream.next_out = reinterpret_cast<Bytef*>(out.data());
    stream.avail_out = static_cast<uInt>(out.size());
    require(inflateInit2(&stream, -MAX_WBITS) == Z_OK, "Cannot initialize zlib");
    const int status = inflate(&stream, Z_FINISH);
    const bool valid = status == Z_STREAM_END && stream.total_out == member.size
                      && stream.total_in == member.compressed;
    inflateEnd(&stream);
    require(valid, "Invalid compressed data");
    out.resize(member.size);
    return out;
}

std::string content(const Bytes& data, const Member& member) {
    const auto start = payload(data, member);
    std::string out;
    if (member.method == stored) {
        require(member.compressed == member.size, "Invalid stored size");
        out.assign(data.begin() + start, data.begin() + start + member.size);
    } else if (member.method == deflate) {
        out = inflateMember(data, start, member);
    } else {
        throw std::runtime_error("Unsupported ZIP compression");
    }
    const auto checksum = crc32(zero, reinterpret_cast<const Bytef*>(out.data()), out.size());
    require(checksum == member.crc, "ZIP CRC mismatch");
    return out;
}
}

void readZip(const std::string& path, Vfs& vfs) {
    const auto data = readFile(path);
    const auto dir = directory(data);
    Index pos = dir.offset;
    Index total = zero;
    for (unsigned i = zero; i < dir.count; ++i) {
        const auto member = readMember(data, pos);
        require(pos <= dir.offset + dir.size, "Central directory overflow");
        require(member.size <= maxTotal - total, "ZIP uncompressed limit exceeded");
        total += member.size;
        vfs.addArchive(member.name, Entry{member.name.ends_with('/'), content(data, member)});
    }
    require(pos == dir.offset + dir.size, "Central directory size mismatch");
}
