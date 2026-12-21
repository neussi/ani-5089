#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    long long minimale = 0;
    int n = 0;
    if (!(std::cin >> minimale >> n)) {
        return 0;
    }

    int planchers = 0;
    int dangereux = 0;

    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long distance = 0;
        std::cin >> nom >> distance;

        const long long retenue = (distance > minimale) ? distance : minimale;
        const long long gainPlancher = (retenue == 0LL) ? 0LL : (minimale * 1000LL) / retenue;

        const char *statut = "OK";
        if (distance < minimale) {
            statut = "PLANCHER";
            ++planchers;
        }

        std::cout << nom << ' ' << gainPlancher << ' ';
        if (distance == 0LL) {
            std::cout << "INFINI";
            ++dangereux;
        } else {
            const long long gainSans = (minimale * 1000LL) / distance;
            std::cout << gainSans;
            if (gainSans >= 10000LL) {
                ++dangereux;
            }
        }
        std::cout << ' ' << statut << '\n';
    }

    std::cout << "PLANCHERS " << planchers << '\n';
    std::cout << "DANGEREUX " << dangereux << '\n';
    return 0;
}
