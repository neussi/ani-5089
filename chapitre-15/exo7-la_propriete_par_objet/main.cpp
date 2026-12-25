#include <iostream>
#include <string>
#include <unordered_map>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    std::string hote;
    int n = 0;
    if (!(std::cin >> hote >> n)) {
        return 0;
    }

    std::unordered_map<std::string, std::string> proprietaire;
    int refus = 0;

    for (int i = 1; i <= n; ++i) {
        std::string acteur;
        std::string action;
        std::string objet;
        std::cin >> acteur >> action >> objet;

        auto it = proprietaire.find(objet);
        if (it == proprietaire.end()) {
            it = proprietaire.emplace(objet, hote).first;
        }

        std::string verdict;
        if (action == "SAISIR") {
            if (it->second == hote) {
                it->second = acteur;
                verdict = "ACCORDE";
            } else if (it->second == acteur) {
                verdict = "DEJA A VOUS";
                ++refus;
            } else {
                verdict = "TENU PAR " + it->second;
                ++refus;
            }
        } else if (action == "LACHER") {
            if (it->second == acteur) {
                it->second = hote;
                verdict = "RENDU";
            } else {
                verdict = "PAS A VOUS";
                ++refus;
            }
        }

        std::cout << i << ' ' << acteur << ' ' << action << ' ' << objet
                  << ' ' << verdict << '\n';
    }

    int libres = 0;
    for (const auto &paire : proprietaire) {
        if (paire.second == hote) {
            ++libres;
        }
    }

    std::cout << "REFUS " << refus << '\n';
    std::cout << "LIBRES " << libres << '\n';
    return 0;
}
