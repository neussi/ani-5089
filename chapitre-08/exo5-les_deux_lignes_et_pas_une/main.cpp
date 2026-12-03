#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    long long winW = 0;
    long long winH = 0;
    int n = 0;
    if (!(std::cin >> winW >> winH >> n)) {
        return 0;
    }

    int bloquantes = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        int cible = 0;
        int taille = 0;
        long long lc = 0;
        long long hc = 0;
        std::cin >> nom >> cible >> taille >> lc >> hc;

        long long execW = winW;
        long long execH = winH;
        std::string verdict;

        if (cible == 0) {
            verdict = "PAS RELIEE";
        } else if (taille == 1) {
            execW = lc;
            execH = hc;
            verdict = "OK";
        } else {
            if (lc != winW || hc != winH) {
                verdict = "BLOQUE";
                ++bloquantes;
            } else {
                verdict = "SANS EFFET";
            }
        }

        std::cout << nom << ' ' << execW << ' ' << execH << ' ' << verdict << '\n';
    }

    std::cout << "BLOQUANTES " << bloquantes << '\n';
    return 0;
}
