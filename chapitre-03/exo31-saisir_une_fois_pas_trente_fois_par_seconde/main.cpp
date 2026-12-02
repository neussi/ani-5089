#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }

    int sans_garde = 0;
    for (int i = 0; i < n; ++i) {
        std::string ev;
        std::cin >> ev;
        if (ev == "enfonce") {
            std::cout << "SAISIR\n";
            ++sans_garde;
        } else if (ev == "repete") {
            std::cout << "RIEN\n";
            ++sans_garde;
        } else if (ev == "relache") {
            std::cout << "LACHER\n";
        }
    }

    std::cout << "SANS_GARDE " << sans_garde << '\n';
    return 0;
}
