#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    long long images = 0;
    int n = 0;
    if (!(std::cin >> images >> n)) {
        return 0;
    }

    long long indexCourant = 0;
    int rendues = 0;

    for (int i = 1; i <= n; ++i) {
        int dessiner = 0;
        std::cin >> dessiner;

        if (dessiner != 0) {
            const long long emprunte = (images > 0) ? indexCourant : 0;
            if (images > 0) {
                indexCourant = (indexCourant + 1) % images;
            }
            ++rendues;
            std::cout << i << " OUI 1 " << emprunte << '\n';
        } else {
            std::cout << i << " NON 0 -\n";
        }
    }

    std::cout << "RENDUES " << rendues << '\n';
    std::cout << "FINS " << (n > 0 ? n : 0) << '\n';
    return 0;
}
