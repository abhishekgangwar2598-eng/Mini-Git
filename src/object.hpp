#pragma once
#include <string>
#include<vector>
namespace minigit {

struct Object {
    std::string type;     // "blob", "tree", "commit"
    std::string content;  // raw body, header stripped
};

// Hash "<type> <len>\0<content>" -> 40-char hex. Header IS part of the hash.
std::string hash_object(const std::string& type, const std::string& content);

// Hash + zlib-compress + write to .minigit/objects/xx/yyyy... Returns hex hash.
std::string write_object(const std::string& type, const std::string& content);

// Read, inflate, parse header. Throws std::runtime_error on failure.
Object read_object(const std::string& hex);

std::string read_file(const std::string& path);

// Build and store a commit object. Returns its hex hash.
std::string write_commit(const std::string& tree,const std::vector<std::string>& parents,const std::string& message);

std::string write_tree(const std::string& dir);
}