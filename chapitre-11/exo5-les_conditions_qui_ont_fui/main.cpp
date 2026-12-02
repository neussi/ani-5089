#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }

    int fuites = 0;
    long long total_branches = 0;

    for (int i = 0; i < n; ++i) {
        std::string fichier;
        std::string zone;
        long long branches = 0;
        std::cin >> fichier >> zone >> branches;

        total_branches += branches;

        std::string verdict = "OK";
        if (zone == "FABRIQUE") {
            if (branches > 1) {
                verdict = "TROP";
            }
        } else if (zone == "INIT") {
            if (branches > 3) {
                verdict = "TROP";
            }
        } else if (zone == "BOUCLE" || zone == "SCENE") {
            if (branches > 0) {
                verdict = "A FUI";
                ++fuites;
            }
        }

        std::cout << fichier << ' ' << verdict << '\n';
    }

    std::cout << "FUITES " << fuites << '\n';
    std::cout << "BRANCHES " << total_branches << '\n';

    return 0;
}
