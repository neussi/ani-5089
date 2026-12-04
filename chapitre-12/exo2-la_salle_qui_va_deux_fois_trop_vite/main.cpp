#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }

    int derives = 0;
    int lents = 0;

    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long pas = 0;
        long long vitesse = 0;
        long long trames = 0;
        long long yeux = 0;
        std::cin >> nom >> pas >> vitesse >> trames >> yeux;

        const __int128 base = static_cast<__int128>(vitesse) * pas * trames;
        const long long posJuste = static_cast<long long>(base / 1000000);
        const long long posFautive = static_cast<long long>((base * yeux) / 1000000);

        const long long pasDemi = pas / 2;
        const __int128 baseRemede = static_cast<__int128>(vitesse) * pasDemi * trames;
        const long long posRemede = static_cast<long long>(baseRemede / 1000000);

        if (posFautive != posJuste) {
            ++derives;
        }
        if (posRemede < posJuste) {
            ++lents;
        }

        std::cout << nom << ' ' << posJuste << ' ' << posFautive << ' ' << posRemede << '\n';
    }

    std::cout << "DERIVES " << derives << '\n';
    std::cout << "LENTS " << lents << '\n';
    return 0;
}
