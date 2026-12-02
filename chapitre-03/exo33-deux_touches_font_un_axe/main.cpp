#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int c = 0;
    if (!(std::cin >> c)) {
        return 0;
    }

    std::vector<long long> echelles(c);
    std::vector<long long> seuils(c);
    for (int i = 0; i < c; ++i) {
        std::string nom;
        std::cin >> nom >> echelles[i] >> seuils[i];
    }

    int t = 0;
    if (!(std::cin >> t)) {
        return 0;
    }

    for (int tour = 0; tour < t; ++tour) {
        long long total = 0;
        for (int i = 0; i < c; ++i) {
            long long raw = 0;
            std::cin >> raw;
            long long contrib = (raw * echelles[i]) / 1000;
            if (std::llabs(contrib) >= seuils[i]) {
                total += contrib;
            }
        }
        std::cout << total << '\n';
    }

    return 0;
}
