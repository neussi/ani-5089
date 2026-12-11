#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }

    int accessibles = 0;

    for (int i = 0; i < n; ++i) {
        std::string nom;
        std::string deplacement;
        std::string rotation;
        int vignettage = 0;
        int avant = 0;
        std::cin >> nom >> deplacement >> rotation >> vignettage >> avant;

        const char *verdict = nullptr;
        if (deplacement == "CONTINU") {
            verdict = "PAS DE TELEPORTATION";
        } else if (rotation == "CONTINUE") {
            verdict = "PAS DE CRANS";
        } else if (deplacement != "LES_DEUX" || rotation != "LES_DEUX") {
            verdict = "PAS DE CHOIX";
        } else if (vignettage == 0) {
            verdict = "PAS DE VIGNETTAGE";
        } else if (avant == 0) {
            verdict = "REGLAGES CACHES";
        } else {
            verdict = "ACCESSIBLE";
            ++accessibles;
        }

        std::cout << nom << ' ' << verdict << '\n';
    }

    std::cout << "ACCESSIBLES " << accessibles << '\n';
    return 0;
}
