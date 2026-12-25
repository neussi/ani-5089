#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

struct Hote {
    std::string nom;
    bool vu = false;
    long long dernier = 0;
};

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    long long peremption = 0;
    int h = 0;
    if (!(std::cin >> peremption >> h)) {
        return 0;
    }

    std::vector<Hote> hotes(static_cast<std::size_t>(h));
    std::unordered_map<std::string, std::size_t> indexParNom;
    for (int i = 0; i < h; ++i) {
        std::cin >> hotes[static_cast<std::size_t>(i)].nom;
        indexParNom[hotes[static_cast<std::size_t>(i)].nom] =
            static_cast<std::size_t>(i);
    }

    int b = 0;
    std::cin >> b;
    for (int i = 0; i < b; ++i) {
        long long instant = 0;
        std::string nom;
        std::cin >> instant >> nom;
        auto it = indexParNom.find(nom);
        if (it != indexParNom.end()) {
            hotes[it->second].vu = true;
            hotes[it->second].dernier = instant;
        }
    }

    long long maintenant = 0;
    std::cin >> maintenant;

    int visibles = 0;
    int perdus = 0;

    for (const Hote &hote : hotes) {
        if (!hote.vu) {
            std::cout << hote.nom << " JAMAIS VU\n";
            continue;
        }
        const long long age = maintenant - hote.dernier;
        if (age <= peremption) {
            ++visibles;
            std::cout << hote.nom << ' ' << hote.dernier << ' ' << age
                      << " VISIBLE\n";
        } else {
            ++perdus;
            std::cout << hote.nom << ' ' << hote.dernier << ' ' << age
                      << " PERDU\n";
        }
    }

    std::cout << "VISIBLES " << visibles << '\n';
    std::cout << "PERDUS " << perdus << '\n';
    return 0;
}
