#include <iostream>
#include <string>

namespace {

long long RacineEntiere(unsigned __int128 s) noexcept {
    if (s == 0) {
        return 0;
    }
    unsigned __int128 bas = 0;
    unsigned __int128 haut = 2000000000ULL;
    if (haut * haut < s) {
        haut = s;
    }
    unsigned __int128 rep = 0;
    while (bas <= haut) {
        const unsigned __int128 mil = bas + (haut - bas) / 2;
        if (mil <= s / mil) {
            rep = mil;
            bas = mil + 1;
        } else {
            haut = mil - 1;
        }
    }
    return static_cast<long long>(rep);
}

} // namespace

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }

    int verticaux = 0;
    int utilisables = 0;

    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long x = 0;
        long long y = 0;
        long long z = 0;
        std::cin >> nom >> x >> y >> z;
        (void)y; // aplatissement : la composante verticale est mise a zero

        const unsigned __int128 xx = static_cast<unsigned __int128>(
            static_cast<__int128>(x) * static_cast<__int128>(x));
        const unsigned __int128 zz = static_cast<unsigned __int128>(
            static_cast<__int128>(z) * static_cast<__int128>(z));
        const long long longueur = RacineEntiere(xx + zz);

        if (longueur <= 100) {
            ++verticaux;
            std::cout << nom << " REGARD VERTICAL\n";
        } else {
            ++utilisables;
            const long long ax = (x * 1000) / longueur;
            const long long az = (z * 1000) / longueur;
            const long long dx = -az;
            const long long dz = ax;
            std::cout << nom << ' ' << ax << ' ' << az << ' ' << dx << ' ' << dz << '\n';
        }
    }

    std::cout << "VERTICAUX " << verticaux << '\n';
    std::cout << "UTILISABLES " << utilisables << '\n';
    return 0;
}
