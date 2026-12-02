#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    long long echelle = 0;
    long long budget = 0;
    int n = 0;
    if (!(std::cin >> echelle >> budget >> n)) {
        return 0;
    }

    int tiennent = 0;
    long long economises = 0;

    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long largeur = 0;
        long long hauteur = 0;
        std::cin >> nom >> largeur >> hauteur;

        long long w_ren = (largeur * echelle) / 1000;
        long long h_ren = (hauteur * echelle) / 1000;
        long long total = w_ren * h_ren * 2;
        long long total_1000 = largeur * hauteur * 2;
        economises += (total_1000 - total);

        std::string statut = "DEPASSE";
        if (total <= budget) {
            statut = "TIENT";
            ++tiennent;
        }

        std::cout << nom << ' ' << w_ren << ' ' << h_ren << ' ' << total << ' ' << statut << '\n';
    }

    std::cout << "TIENNENT " << tiennent << '\n';
    std::cout << "ECONOMISES " << economises << '\n';

    return 0;
}
