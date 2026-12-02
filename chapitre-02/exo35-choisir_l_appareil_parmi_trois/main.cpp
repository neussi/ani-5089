#include <algorithm>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int d = 0;
    if (!(std::cin >> d)) {
        return 0;
    }

    std::unordered_map<std::string, std::string> states;
    std::vector<std::string> ready;
    for (int i = 0; i < d; ++i) {
        std::string serie;
        std::string etat;
        std::string modele;
        std::cin >> serie >> etat >> modele;
        states[serie] = etat;
        if (etat == "device") {
            ready.push_back(serie);
        }
    }

    std::string cible;
    std::cin >> cible;

    if (cible != "-") {
        auto it = states.find(cible);
        if (it == states.end()) {
            std::cout << "ERREUR cible introuvable\n";
        } else if (it->second != "device") {
            std::cout << "ERREUR " << cible << " est " << it->second << '\n';
        } else {
            std::cout << cible << '\n';
        }
    } else {
        if (ready.empty()) {
            std::cout << "ERREUR aucun appareil\n";
        } else if (ready.size() == 1) {
            std::cout << ready[0] << '\n';
        } else {
            std::sort(ready.begin(), ready.end());
            std::cout << "ERREUR plusieurs appareils\n";
            for (const std::string &s : ready) {
                std::cout << s << '\n';
            }
        }
    }

    return 0;
}
