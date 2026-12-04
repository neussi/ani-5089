#include <iostream>
#include <sstream>
#include <string>

namespace {

int MainDeLUsage(const std::string &u) {
    // Retourne 1 pour la main droite, 2 pour la main gauche, 0 si inconnu.
    if (u == "MENU" || u == "MOVE" ||
        u == "SELECT_LEFT" || u == "GRAB_LEFT" ||
        u == "AIM_POSE_LEFT" || u == "GRIP_POSE_LEFT" ||
        u == "HAPTIC_LEFT") {
        return 2;
    }
    if (u == "SELECT" || u == "GRAB" ||
        u == "AIM_POSE" || u == "GRIP_POSE" ||
        u == "HAPTIC" || u == "MOVE_RIGHT") {
        return 1;
    }
    return 0;
}

} // namespace

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }
    std::string restePremiereLigne;
    std::getline(std::cin, restePremiereLigne);

    int totalDeuxMains = 0;
    for (int i = 0; i < n; ++i) {
        std::string ligne;
        if (!std::getline(std::cin, ligne)) {
            break;
        }
        if (!ligne.empty() && ligne.back() == '\r') {
            ligne.pop_back();
        }

        std::istringstream iss(ligne);
        std::string nom;
        if (!(iss >> nom)) {
            continue;
        }

        int droite = 0;
        int gauche = 0;
        std::string usage;
        while (iss >> usage) {
            const int m = MainDeLUsage(usage);
            if (m == 1) {
                ++droite;
            } else if (m == 2) {
                ++gauche;
            }
        }

        const bool deuxMains = (droite > 0 && gauche > 0);
        if (deuxMains) {
            ++totalDeuxMains;
        }

        std::cout << nom << ' ' << droite << ' ' << gauche << ' '
                  << (deuxMains ? "DEUX MAINS" : "UNE MAIN") << '\n';
    }

    std::cout << "DEUX MAINS " << totalDeuxMains << '\n';
    return 0;
}
