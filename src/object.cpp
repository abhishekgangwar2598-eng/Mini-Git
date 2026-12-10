#include "object.hpp"
#include<zlib.h>
#include<cstdlib>
#include<ctime>
#include<filesystem>
#include<fstream>
#include<sstream>
#include<stdexcept>
#include<map>
#include "sha1.cpp"

namespace fs = std::filesystem;

namespace minigit{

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

std::string hash_object(const std::string& type, const std::string& content){
    return to_hex(sha1(with_header(type, content)));
}

static std::string deflate_str(const std::string& in){
    uLongf bound = compressBound(in.size());
    std::string out(bound,'\0');
    if(compress(reinterpret_cast<Bytef*>(&out[0]),&bound,
    reinterpret_cast<const Bytef*>(in.data()),in.size()) != Z_OK)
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
    do{
        zs.next_out = reinterpret_cast<Bytef*>(buf);
        zs.avail_out = sizeof(buf);
        ret = inflate(&zs,Z_NO_FLUSH);
        if (ret != Z_OK && ret != Z_STREAM_END){
            inflateEnd(&zs);
            throw std::runtime_error("zlib inflate failed");
        }
        out.append(buf,sizeof(buf)-zs.avail_out);
    }while(ret != Z_STREAM_END);
    inflateEnd(&zs);
    return out;
}

static fs::path object_path(const std::string& hex){
    return fs::path(".minigit") / "objects" / hex.substr(0, 2) / hex.substr(2);
}

std::string write_object(const std::string& type, const std::string& content) {
    std::string full = with_header(type, content);
    std::string hex = to_hex(sha1(full));
    fs::path p = object_path(hex);
    if(fs::exists(p))return hex;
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
    return{raw.substr(0,sp),raw.substr(nul + 1)};
}
static std::string hex_to_raw(const std::string &hex){
    std::string raw;
    for(size_t i =0;i<hex.size();i +=2){
        raw.push_back(static_cast<char>(std::stoi(hex.substr(i,2),nullptr,16)));
    }
    return raw;
}   
std::string write_tree(const std::string &dir){
    std::map<std::string,std::string> entries; 

    for(const auto &e: fs::directory_iterator(dir)){
        std::string name = e.path().filename().string();
        if(name== ".minigit" || name ==".git")continue;

        if(e.is_directory()){
            std::string hex = write_tree(e.path().string());
            entries[name+'/'] = "40000 " + name + '\0' + hex_to_raw(hex);
        }
        else if(e.is_regular_file()){
            std::string hex = write_object("blob",read_file(e.path().string()));
            bool exec = (e.status().permissions() & fs::perms::owner_exec)!= fs::perms::none;
            entries[name] = std::string(exec ? "100755 " : "100644 ") + name + '\0' + hex_to_raw(hex);
        }
    }
    std::string content ;
    for(const auto &kv : entries)content += kv.second;
    return write_object("tree",content);
    }

static std::string signature(const std::string& who){
    auto env = [](const std::string& k,const std::string& def){
        const char* v = std::getenv(k.c_str());
        return v ? std::string(v) : def;
    };
    std::string name  = env("GIT_" + who + "_NAME",  "MiniGit User");
    std::string email = env("GIT_" + who + "_EMAIL", "user@minigit");
    std::string date  = env("GIT_" + who + "_DATE",std::to_string(std::time(nullptr)) + " +0000");
    return name + " <" + email + "> " + date;
}

std::string write_commit(const std::string& tree,
                        const std::vector<std::string>& parents,
                        const std::string& message){
    std::string content = "tree " + tree + "\n";
    for (const auto& p : parents) content += "parent " + p + "\n";
    content += "author " + signature("AUTHOR") + "\n";
    content += "committer " + signature("COMMITTER") + "\n";
    content += "\n" + message;
    if(message.empty() || message.back() != '\n') content += "\n";
    return write_object("commit", content);
}

}
