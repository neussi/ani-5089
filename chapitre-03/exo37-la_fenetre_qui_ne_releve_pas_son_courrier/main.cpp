#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int p = 0;
    int f = 0;
    if (!(std::cin >> p >> f)) {
        return 0;
    }

    int sans_releve = 0;
    int premier = 0;

    for (int tour = 1; tour <= f; ++tour) {
        std::string action;
        std::cin >> action;
        if (action == "releve") {
            sans_releve = 0;
            std::cout << sans_releve << " VIVANTE\n";
        } else {
            ++sans_releve;
            if (sans_releve >= p) {
                if (premier == 0) {
                    premier = tour;
                }
                std::cout << sans_releve << " MORTE\n";
            } else {
                std::cout << sans_releve << " VIVANTE\n";
            }
        }
    }

    std::cout << "PREMIER " << premier << '\n';
    return 0;
}
