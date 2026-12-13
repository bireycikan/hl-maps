#include "report.h"
#include <cstdio>

static int errors = 0;

void report_error(const std::string& message) {
    std::printf("  ERROR %s\n", message.c_str());
    errors++;
}

void count_error() { errors++; }

int error_count() { return errors; }
