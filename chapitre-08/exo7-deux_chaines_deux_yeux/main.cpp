#include <cstdlib>
#include <iostream>
#include <string>

struct OeilAnneau {
    int suivant = 0;
    bool emprunte = false;
    int rendus = 0;
};

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int images = 0;
    int n = 0;
    if (!(std::cin >> images >> n)) {
        return 0;
    }

    OeilAnneau gauche;
    OeilAnneau droit;
    int desync = 0;

    for (int tour = 1; tour <= n; ++tour) {
        std::string oeil;
        std::string cmd;
        std::cin >> oeil >> cmd;

        OeilAnneau &cible = (oeil == "G") ? gauche : droit;

        if (cmd == "EMPRUNTE") {
            if (cible.emprunte) {
                std::cout << tour << ' ' << oeil << " EMPRUNTE REFUSE\n";
            } else {
                cible.emprunte = true;
                std::cout << tour << ' ' << oeil << " EMPRUNTE " << cible.suivant << '\n';
            }
        } else if (cmd == "REND") {
            if (!cible.emprunte) {
                std::cout << tour << ' ' << oeil << " REND REFUSE\n";
            } else {
                std::cout << tour << ' ' << oeil << " REND " << cible.suivant << '\n';
                cible.suivant = (cible.suivant + 1) % images;
                cible.emprunte = false;
                ++cible.rendus;
            }
        }

        int diff = std::abs(gauche.rendus - droit.rendus);
        if (diff > 1 && desync == 0) {
            desync = tour;
        }
    }

    std::cout << "DECALAGE " << std::abs(gauche.rendus - droit.rendus) << '\n';
    std::cout << "DESYNC " << desync << '\n';
    return 0;
}
