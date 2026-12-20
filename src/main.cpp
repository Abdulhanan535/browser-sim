#include <iostream>
#include <string>

#include "Cli.hpp"

using namespace std;

namespace {

bool parseCapacity(const string& text, int& capacity) {
    if (text.empty()) return false;
    long long value = 0;
    for (int i = 0; i < (int)text.size(); ++i) {
        char ch = text[i];
        if (ch < '0' || ch > '9') return false;
        int digit = ch - '0';
        if (value > (2147483647LL - digit) / 10) return false;
        value = value * 10 + digit;
    }
    if (value < 1) return false;
    capacity = (int)value;
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    int cacheCapacity = 5;
    if (argc > 1 && !parseCapacity(argv[1], cacheCapacity)) {
        cerr << "usage: browser [cache-capacity]\n";
        return 1;
    }

    browser::Cli cli(cacheCapacity, "data/state.txt");
    cli.run();
    return 0;
}
