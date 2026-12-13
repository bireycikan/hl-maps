#include <cstdio>
#include <string>
#include "map_program.h"
#include "skybox.h"

int main(int argc, char** argv) {
    std::string command = argc > 1 ? argv[1] : "";
    if (command == "sky" && argc == 3) {
        write_skybox(argv[2], sky_shade);
        return 0;
    }
    std::fprintf(stderr, "usage: %s sky <output prefix>\n", argv[0]);
    return 2;
}
