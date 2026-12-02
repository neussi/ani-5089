#include <iostream>
#include <string>
#include <unordered_set>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int e = 0;
    if (!(std::cin >> e)) {
        return 0;
    }

    std::unordered_set<std::string> offertes;
    for (int i = 0; i < e; ++i) {
        std::string ext;
        std::cin >> ext;
        offertes.insert(ext);
    }

    int f = 0;
    std::cin >> f;

    int renoncees = 0;
    for (int i = 0; i < f; ++i) {
        std::string fonction;
        std::string ext;
        std::cin >> fonction >> ext;

        if (offertes.find(ext) != offertes.end()) {
            std::cout << fonction << " DISPONIBLE\n";
        } else {
            std::cout << fonction << " RENONCEE\n";
            ++renoncees;
        }
    }

    std::cout << "OFFERTES " << e << '\n';
    std::cout << "RENONCEES " << renoncees << '\n';

    return 0;
}
