#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }

    int partiels = 0;
    int sauts = 0;

    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long centre = 0;
        long long haut = 0;
        long long cote = 0;
        long long volume = 0;
        std::cin >> nom >> centre >> haut >> cote >> volume;

        const long long bloques = centre + haut + cote;
        const long long occlusion3 = (bloques * 1000LL) / 3LL;
        const long long volResult = (volume * (1000LL - occlusion3)) / 1000LL;
        const long long occlusion1 = (centre != 0LL) ? 1000LL : 0LL;

        const char *verdict = "PARTIEL";
        if (bloques == 0LL) {
            verdict = "LIBRE";
        } else if (bloques == 3LL) {
            verdict = "OCCLUS";
        } else {
            verdict = "PARTIEL";
            ++partiels;
        }

        const long long ecart = (occlusion3 > occlusion1) ? (occlusion3 - occlusion1) : (occlusion1 - occlusion3);
        if (ecart > 333LL) {
            ++sauts;
        }

        std::cout << nom << ' ' << occlusion3 << ' ' << volResult << ' ' << occlusion1 << ' ' << verdict << '\n';
    }

    std::cout << "PARTIELS " << partiels << '\n';
    std::cout << "SAUTS " << sauts << '\n';
    return 0;
}
