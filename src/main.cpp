#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include "object.hpp"

namespace fs = std::filesystem;
using namespace minigit;

static int cmd_init() {
    fs::create_directories(".minigit/objects");
    fs::create_directories(".minigit/refs/heads");
    std::ofstream(".minigit/HEAD") << "ref: refs/heads/main\n";
    std::cout << "Initialized empty MiniGit repository in "
    << fs::absolute(".minigit").string() << "\n";
    return 0;
}

static int cmd_hash_object(int argc, char** argv) {
    bool write = false;
    std::string path;
    for (int i=2;i<argc;i++){
        std::string a = argv[i];
        if (a == "-w") write = true;
        else path = a;
    }
    if (path.empty()){
        std::cerr << "usage: minigit hash-object [-w] <file>\n";
        return 1;
    }
    std::string content = read_file(path);
    std::cout << (write ? write_object("blob",content) : hash_object("blob",content)) << "\n";
    return 0;
}

static int cmd_cat_file(int argc, char** argv) {
    if (argc != 4){
        std::cerr << "usage: minigit cat-file (-t|-s|-p) <hash>\n";
        return 1;
    }
    std::string flag = argv[2];
    Object o = read_object(argv[3]);
    if(flag == "-t") std::cout << o.type << "\n";
    else if(flag == "-s") std::cout << o.content.size() << "\n";
    else if(flag == "-p") std::cout << o.content;  // trees/commits get pretty-printing later
    else{
        std::cerr << "unknown flag " << flag << "\n";
        return 1;
    }
    return 0;
}
static int cmd_write_tree(){
    std::cout << write_tree(".") <<"\n";
    return 0;
}
static int cmd_commit_tree(int argc,char** argv) {
    // minigit commit-tree <tree> [-p <parent>]... -m <message>
    if (argc < 5){std::cerr << "usage: minigit commit-tree <tree> [-p <parent>] -m <message>\n"; return 1; }
    std::string tree = argv[2],message;
    std::vector<std::string> parents;
    for (int i=3;i<argc;++i){
        std::string a = argv[i];
        if (a == "-p" && i+1< argc)parents.push_back(argv[++i]);
        else if (a == "-m" && i+1 < argc) message = argv[++i];
    }
    if(message.empty()){std::cerr << "error: a message (-m) is required\n";return 1;}
    std::cout << write_commit(tree,parents,message) << "\n";
    return 0;
}

int main(int argc,char** argv){
    if (argc < 2){std::cerr << "usage: minigit <command> [args]\n"; return 1;}
    std::string cmd = argv[1];
    try{
        if(cmd == "init") return cmd_init();
        if(cmd == "hash-object") return cmd_hash_object(argc, argv);
        if(cmd == "write-tree") return cmd_write_tree();
        if(cmd == "cat-file") return cmd_cat_file(argc, argv);
        if(cmd == "write-commit") return cmd_commit_tree(argc,argv);
        std::cerr << "minigit: unknown command '" << cmd << "'\n";
        return 1;
    }catch(const std::exception& e){
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }
}