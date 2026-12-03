#include <iostream>
#include <sstream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }
    std::string dummy;
    std::getline(std::cin, dummy);

    int survivants = 0;
    for (int i = 0; i < n; ++i) {
        std::string line;
        std::getline(std::cin, line);
        std::istringstream iss(line);
        std::string nom;
        if (!(iss >> nom)) {
            continue;
        }

        int posDetruit = -1;
        int posRecree = -1;
        bool hasReenregistre = false;

        std::string mot;
        int idx = 0;
        while (iss >> mot) {
            if (mot == "DETRUIT" && posDetruit == -1) {
                posDetruit = idx;
            } else if (mot == "RECREE" && posRecree == -1) {
                posRecree = idx;
            } else if (mot == "REENREGISTRE") {
                hasReenregistre = true;
            }
            ++idx;
        }

        std::string verdict;
        if (posDetruit != -1 && posRecree != -1 && posRecree < posDetruit) {
            verdict = "MAUVAIS ORDRE";
        } else if (posDetruit == -1 || posRecree == -1) {
            verdict = "CHAINE PERIMEE";
        } else if (!hasReenregistre) {
            verdict = "POIGNEES PERDUES";
        } else {
            verdict = "SURVIT";
            ++survivants;
        }

        std::cout << nom << ' ' << verdict << '\n';
    }

    std::cout << "SURVIVANTS " << survivants << '\n';
    return 0;
}
