#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }

    int casques = 0;
    int replis = 0;
    int refus = 0;

    for (int i = 0; i < n; ++i) {
        std::string nom;
        int env = 0;
        int loader = 0;
        int direct = 0;
        int sim = 0;
        std::cin >> nom >> env >> loader >> direct >> sim;

        std::string chemin = "AUCUN";
        if (env == 1) {
            chemin = "ENV";
            ++casques;
        } else if (loader == 1) {
            chemin = "LOADER";
            ++casques;
        } else if (direct == 1) {
            chemin = "DIRECT";
            ++casques;
        } else if (sim == 1) {
            chemin = "SIM";
            ++replis;
        } else {
            ++refus;
        }

        std::cout << nom << ' ' << chemin << '\n';
    }

    std::cout << "CASQUES " << casques << '\n';
    std::cout << "REPLIS " << replis << '\n';
    std::cout << "REFUS " << refus << '\n';

    return 0;
}
