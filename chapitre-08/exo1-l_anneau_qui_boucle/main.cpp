#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int images = 0;
    int n = 0;
    if (!(std::cin >> images >> n)) {
        return 0;
    }

    int suivant = 0;
    bool emprunte = false;
    int prets = 0;

    for (int tour = 1; tour <= n; ++tour) {
        std::string cmd;
        std::cin >> cmd;
        if (cmd == "EMPRUNTE") {
            if (emprunte) {
                std::cout << tour << " EMPRUNTE REFUSE\n";
            } else {
                emprunte = true;
                ++prets;
                std::cout << tour << " EMPRUNTE " << suivant << '\n';
            }
        } else if (cmd == "REND") {
            if (!emprunte) {
                std::cout << tour << " REND REFUSE\n";
            } else {
                std::cout << tour << " REND " << suivant << '\n';
                suivant = (suivant + 1) % images;
                emprunte = false;
            }
        }
    }

    std::cout << "PRETS " << prets << '\n';
    return 0;
}
