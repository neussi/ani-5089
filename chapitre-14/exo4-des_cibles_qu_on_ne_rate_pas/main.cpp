#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    long long facteur = 0;
    long long reference = 0;
    int n = 0;
    if (!(std::cin >> facteur >> reference >> n)) {
        return 0;
    }

    const long long angleMinimal = facteur * reference;
    int tropPetites = 0;

    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long largeur = 0;
        long long distance = 0;
        std::cin >> nom >> largeur >> distance;

        const long long angle = (distance == 0LL) ? 0LL : (largeur * 5700LL) / distance;
        const long long largeurMin = (angleMinimal * distance) / 5700LL;

        const char *verdict = "ASSEZ GRANDE";
        if (angle < angleMinimal) {
            verdict = "TROP PETITE";
            ++tropPetites;
        }

        std::cout << nom << ' ' << angle << ' ' << largeurMin << ' ' << verdict << '\n';
    }

    std::cout << "TROP PETITES " << tropPetites << '\n';
    std::cout << "MINIMUM ANGLE " << angleMinimal << '\n';
    return 0;
}
