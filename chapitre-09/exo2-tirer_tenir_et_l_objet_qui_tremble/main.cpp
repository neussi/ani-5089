#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }

    int precedent = 0;
    int fronts = 0;
    int niveaux = 0;

    for (int i = 0; i < n; ++i) {
        int presse = 0;
        std::cin >> presse;
        const int etat = (presse != 0) ? 1 : 0;

        if (precedent == 0 && etat == 1) {
            ++fronts;
        }
        if (etat == 1) {
            ++niveaux;
        }
        precedent = etat;
    }

    std::cout << "BALLES FRONT " << fronts << '\n';
    std::cout << "BALLES NIVEAU " << niveaux << '\n';
    std::cout << "TENU NIVEAU " << niveaux << '\n';
    std::cout << "TENU FRONT " << fronts << '\n';
    return 0;
}
