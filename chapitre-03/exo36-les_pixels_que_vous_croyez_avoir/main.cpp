#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }

    int lisible = 0;
    for (int i = 0; i < n; ++i) {
        long long largeur = 0;
        long long hauteur = 0;
        long long echelle = 0;
        long long champ = 0;
        std::cin >> largeur >> hauteur >> echelle >> champ;

        long long w_real = (largeur * echelle) / 100;
        long long h_real = (hauteur * echelle) / 100;
        long long ppd = (w_real + champ / 2) / champ;
        if (ppd >= 15) {
            ++lisible;
        }

        std::cout << w_real << ' ' << h_real << ' ' << ppd << '\n';
    }

    std::cout << "LISIBLE " << lisible << '\n';
    return 0;
}
