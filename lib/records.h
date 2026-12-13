#pragma once
#include <string>
#include <vector>

struct Record {
    std::string where;
    std::vector<std::string> words;
    double number(size_t i) const;
    std::string rest(size_t from) const;
};

std::vector<Record> read_records(const std::string& path);
