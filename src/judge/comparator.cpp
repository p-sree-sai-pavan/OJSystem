#include "comparator.h"
#include <fstream>
#include <sstream>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <algorithm>

static std::string read_file(const std::string& path) {
    std::ifstream f(path);
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

static std::string rtrim(std::string s) {
    while (!s.empty() && (s.back() == ' ' || s.back() == '\r'))
        s.pop_back();
    return s;
}

static bool strict_compare(const std::string& expected, const std::string& got) {
    std::istringstream e(expected), g(got);
    std::string el, gl;
    while (true) {
        bool he = (bool)std::getline(e, el);
        bool hg = (bool)std::getline(g, gl);
        if (!he && !hg) return true;
        if (he != hg)   return false;
        if (rtrim(el) != rtrim(gl)) return false;
    }
}

static bool float_compare(const std::string& expected, const std::string& got,
                           double eps) {
    std::istringstream e(expected), g(got);
    double ev, gv;
    while (e >> ev) {
        if (!(g >> gv)) return false;
        if (std::fabs(ev - gv) > eps) return false;
    }
    return !(g >> gv); // got must also be exhausted
}

bool compare_output(const std::string& input_file,
                    const std::string& expected_file,
                    const std::string& user_output_file,
                    const CompareConfig& cfg) {
    if (cfg.mode == CompareMode::CUSTOM) {
        std::string cmd = cfg.checker_path + " " + input_file
                          + " " + expected_file + " " + user_output_file;
        return std::system(cmd.c_str()) == 0;
    }
    std::string exp = read_file(expected_file);
    std::string got = read_file(user_output_file);
    if (cfg.mode == CompareMode::FLOAT_EPS)
        return float_compare(exp, got, cfg.epsilon);
    return strict_compare(exp, got);
}