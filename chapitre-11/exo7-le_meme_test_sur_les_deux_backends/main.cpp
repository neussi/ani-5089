#include <cstdlib>
#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    long long tolerance = 0;
    int n = 0;
    if (!(std::cin >> tolerance >> n)) {
        return 0;
    }

    int divergents = 0;

    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long val_sim = 0;
        long long val_casque = 0;
        std::cin >> nom >> val_sim >> val_casque;

        long long ecart = std::llabs(val_sim - val_casque);
        std::string verdict;
        if (ecart == 0) {
            verdict = "IDENTIQUE";
        } else if (ecart <= tolerance) {
            verdict = "TOLERE";
        } else {
            verdict = "DIVERGE";
            ++divergents;
        }

        std::cout << nom << ' ' << ecart << ' ' << verdict << '\n';
    }

    int prouve = (n > 0 && divergents == 0) ? 1 : 0;
    std::cout << "DIVERGENTS " << divergents << '\n';
    std::cout << "PROUVE " << prouve << '\n';

    return 0;
}
