#include <cstdio>
#include <cstring>

#include "ct_test.hpp"

int main(int argc, char** argv) {
    const char* filter = argc > 1 ? argv[1] : nullptr;
    int run = 0;
    for (auto& c : cttest::registry()) {
        if (filter && !std::strstr(c.name, filter)) continue;
        int before = cttest::failures();
        c.fn();
        ++run;
        std::printf("%s %s\n", cttest::failures() == before ? "[ OK ]" : "[FAIL]", c.name);
    }
    std::printf("\n%d tests, %d failed checks\n", run, cttest::failures());
    return cttest::failures() == 0 ? 0 : 1;
}
