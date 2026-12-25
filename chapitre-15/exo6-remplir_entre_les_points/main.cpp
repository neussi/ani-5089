#include <cstdlib>
#include <iostream>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    long long images = 0;
    int n = 0;
    if (!(std::cin >> images >> n)) {
        return 0;
    }

    std::vector<long long> positions(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i) {
        std::cin >> positions[static_cast<std::size_t>(i)];
    }

    long long numImage = 0;
    long long sautMax = 0;

    if (n >= 1) {
        for (int seg = 0; seg + 1 < n; ++seg) {
            const long long depart = positions[static_cast<std::size_t>(seg)];
            const long long arrivee =
                positions[static_cast<std::size_t>(seg + 1)];
            const long long ecart = std::llabs(arrivee - depart);
            if (ecart > sautMax) {
                sautMax = ecart;
            }

            for (long long i = 0; i < images; ++i) {
                const long long fraction = (i * 1000) / images;
                const long long pos =
                    depart + ((arrivee - depart) * i) / images;
                std::cout << numImage << ' ' << fraction << ' ' << pos << '\n';
                ++numImage;
            }
        }

        std::cout << numImage << " 1000 "
                  << positions[static_cast<std::size_t>(n - 1)] << '\n';
        ++numImage;
    }

    std::cout << "IMAGES " << numImage << '\n';
    std::cout << "SAUT " << sautMax << '\n';
    return 0;
}
