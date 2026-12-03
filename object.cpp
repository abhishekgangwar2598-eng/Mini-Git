#include "object.hpp"
#include<zlib.h>

#include<filesystem>
#include<fstream>
#include<sstream>
#include<stdexcept>

#include "sha1.hpp"

namespace fs = std::filesystem;

namespace minigit {

static std::string with_header(const std::string& type, const std::string& content) {
    return type + " " + std::to_string(content.size()) + '\0' + content;
}

std::string read_file(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("cannot open " + path);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

std::string hash_object(const std::string& type, const std::string& content) {
    return to_hex(sha1(with_header(type, content)));
}

static std::string deflate_str(const std::string& in) {
    uLongf bound = compressBound(in.size());
    std::string out(bound, '\0');
    if (compress(reinterpret_cast<Bytef*>(&out[0]), &bound,
                 reinterpret_cast<const Bytef*>(in.data()), in.size()) != Z_OK)
        throw std::runtime_error("zlib compress failed");
    out.resize(bound);
    return out;
}

static std::string inflate_str(const std::string& in) {
    z_stream zs{};
    if (inflateInit(&zs) != Z_OK) throw std::runtime_error("inflateInit failed");
    zs.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(in.data()));
    zs.avail_in = static_cast<uInt>(in.size());
    std::string out;
    char buf[8192];
    int ret;
    do {
        zs.next_out = reinterpret_cast<Bytef*>(buf);
        zs.avail_out = sizeof(buf);
        ret = inflate(&zs, Z_NO_FLUSH);
        if (ret != Z_OK && ret != Z_STREAM_END) {
            inflateEnd(&zs);
            throw std::runtime_error("zlib inflate failed");
        }
        out.append(buf, sizeof(buf) - zs.avail_out);
    } while (ret != Z_STREAM_END);
    inflateEnd(&zs);
    return out;
}

static fs::path object_path(const std::string& hex) {
    return fs::path(".minigit") / "objects" / hex.substr(0, 2) / hex.substr(2);
}

std::string write_object(const std::string& type, const std::string& content) {
    std::string full = with_header(type, content);
    std::string hex = to_hex(sha1(full));
    fs::path p = object_path(hex);
    if (fs::exists(p)) return hex;  // content-addressed: same content, same object
    fs::create_directories(p.parent_path());
    std::ofstream out(p, std::ios::binary);
    std::string z = deflate_str(full);
    out.write(z.data(), static_cast<std::streamsize>(z.size()));
    return hex;
}

Object read_object(const std::string& hex) {
    if (hex.size() != 40) throw std::runtime_error("expected a full 40-char hash");
    fs::path p = object_path(hex);
    if (!fs::exists(p)) throw std::runtime_error("object not found: " + hex);
    std::string raw = inflate_str(read_file(p.string()));
    size_t nul = raw.find('\0');
    size_t sp = raw.find(' ');
    if (nul == std::string::npos || sp == std::string::npos || sp > nul)
        throw std::runtime_error("corrupt object header");
    return {raw.substr(0, sp), raw.substr(nul + 1)};
}

}