#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    long long vitesse = 0;
    long long defaut = 0;
    int n = 0;
    if (!(std::cin >> vitesse >> defaut >> n)) {
        return 0;
    }

    int bornes = 0;
    long long total = 0;

    for (int i = 0; i < n; ++i) {
        long long pas = 0;
        std::cin >> pas;

        const bool estBorne = (pas < 0 || pas > 250000);
        const long long pasRetenu = estBorne ? defaut : pas;
        if (estBorne) {
            ++bornes;
        }

        const long long distance = static_cast<long long>(
            (static_cast<__int128>(vitesse) * pasRetenu) / 1000000);
        total += distance;

        std::cout << pasRetenu << ' ' << distance << ' ' << (estBorne ? "BORNE" : "OK") << '\n';
    }

    std::cout << "BORNES " << bornes << '\n';
    std::cout << "TOTAL " << total << '\n';
    return 0;
}
