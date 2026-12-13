#include "records.h"
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <stdexcept>

double Record::number(size_t i) const {
    if (i >= words.size()) throw std::runtime_error(where + ": missing number");
    char* end = nullptr;
    double v = std::strtod(words[i].c_str(), &end);
    if (*end) throw std::runtime_error(where + ": not a number: " + words[i]);
    return v;
}

std::string Record::rest(size_t from) const {
    std::string s;
    for (size_t i = from; i < words.size(); i++) s += (s.empty() ? "" : " ") + words[i];
    return s;
}

std::vector<Record> read_records(const std::string& path) {
    std::ifstream f(path);
    if (!f) throw std::runtime_error("cannot read " + path);
    std::vector<Record> out;
    std::string line;
    for (int n = 1; std::getline(f, line); n++) {
        Record r{path + ":" + std::to_string(n), {}};
        std::istringstream in(line);
        for (std::string w; in >> w;) r.words.push_back(w);
        if (!r.words.empty()) out.push_back(r);
    }
    return out;
}
