#include "compiler.h"
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <filesystem>

CompileResult compile(const std::string& src_path, const std::string& bin_dir) {
    namespace fs = std::filesystem;
    fs::create_directories(bin_dir);

    // derive binary name from source filename (stem)
    std::string stem = fs::path(src_path).stem().string();
    std::string bin  = bin_dir + "/" + stem;
    std::string ce   = bin_dir + "/" + stem + "_ce.txt";

    std::string cmd = "g++ -O2 -std=c++17 -o " + bin + " " + src_path
                      + " 2> " + ce;
    int ret = std::system(cmd.c_str());

    if (ret != 0) {
        std::ifstream f(ce);
        std::ostringstream ss;
        ss << f.rdbuf();
        return {false, ss.str(), ""};
    }
    return {true, "", bin};
}