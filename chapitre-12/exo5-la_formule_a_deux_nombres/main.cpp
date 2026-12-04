#include <iostream>
#include <string>

namespace {

struct Prediction {
    long long pixels = 0;
    long long gpu = 0;
};

Prediction Predire(long long fixe, long long pente, long long largeur, long long hauteur, long long echelle) {
    const long long largRendue = (largeur * echelle) / 1000;
    const long long hautRendue = (hauteur * echelle) / 1000;
    const long long pixels = largRendue * hautRendue;
    const long long gpu = fixe + static_cast<long long>((static_cast<__int128>(pente) * pixels) / 1000000);
    return { pixels, gpu };
}

} // namespace

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    long long fixe = 0;
    long long pente = 0;
    long long budget = 0;
    int n = 0;
    if (!(std::cin >> fixe >> pente >> budget >> n)) {
        return 0;
    }

    int tiennent = 0;

    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long largeur = 0;
        long long hauteur = 0;
        long long echelle = 0;
        std::cin >> nom >> largeur >> hauteur >> echelle;

        const Prediction pred = Predire(fixe, pente, largeur, hauteur, echelle);
        const bool tient = (pred.gpu <= budget);
        if (tient) {
            ++tiennent;
        }

        long long meilleure = -1;
        for (long long s = 200; s <= 2000; s += 5) {
            if (Predire(fixe, pente, largeur, hauteur, s).gpu <= budget) {
                meilleure = s;
            }
        }

        std::cout << nom << ' ' << pred.pixels << ' ' << pred.gpu << ' '
                  << (tient ? "TIENT" : "DEPASSE") << ' ';
        if (meilleure < 0) {
            std::cout << "AUCUNE\n";
        } else {
            std::cout << meilleure << '\n';
        }
    }

    std::cout << "TIENNENT " << tiennent << '\n';
    return 0;
}
