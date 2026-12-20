#include <fstream>
#include <iostream>
#include <string>

using namespace std;

namespace {

string pageUrl(int index) {
    return "https://site" + to_string(index % 25) + ".example.com/page" + to_string(index);
}

}  // namespace

int main() {
    const int pageTotal = 200;
    const int visitTotal = 1200;
    const int linkTotal = 300;
    const long long baseTime = 1766000000LL;

    ofstream out("data/dataset.txt");
    if (!out.is_open()) {
        cerr << "cannot open data/dataset.txt\n";
        return 1;
    }

    for (int i = 0; i < visitTotal; ++i) {
        int page = (i * 13) % pageTotal;
        out << "VISIT " << (baseTime + i * 3) << ' ' << pageUrl(page) << '\n';
    }
    for (int i = 0; i < linkTotal; ++i) {
        int from = (i * 7) % pageTotal;
        int to = (from + 1 + i % 9) % pageTotal;
        out << "LINK " << pageUrl(from) << ' ' << pageUrl(to) << '\n';
    }

    out.close();
    cout << "wrote " << (visitTotal + linkTotal) << " records to data/dataset.txt\n";
    return 0;
}
