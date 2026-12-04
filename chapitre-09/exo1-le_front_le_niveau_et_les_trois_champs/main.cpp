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

    for (int i = 1; i <= n; ++i) {
        int presse = 0;
        int lie = 0;
        std::cin >> presse >> lie;

        const int actif = (lie != 0) ? 1 : 0;
        const int courant = (actif != 0 && presse != 0) ? 1 : 0;
        const int change = (courant != precedent) ? 1 : 0;

        if (courant == 1 && change == 1) {
            ++fronts;
        }
        if (courant == 1) {
            ++niveaux;
        }

        std::cout << i << ' ' << courant << ' ' << change << ' ' << actif << '\n';
        precedent = courant;
    }

    std::cout << "FRONTS " << fronts << '\n';
    std::cout << "NIVEAUX " << niveaux << '\n';
    return 0;
}
