#include <iostream>
#include <map>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int a = 0;
    if (!(std::cin >> a)) {
        return 0;
    }

    // 1 = entree, 2 = sortie
    std::map<std::string, int> actions;
    int entrees = 0;
    int sorties = 0;

    for (int i = 0; i < a; ++i) {
        std::string nom;
        std::string type;
        std::cin >> nom >> type;
        if (type == "HAPTIC") {
            actions[nom] = 2;
            ++sorties;
        } else if (type == "BOOL" || type == "FLOAT" || type == "VEC2" || type == "POSE") {
            actions[nom] = 1;
            ++entrees;
        }
    }

    int o = 0;
    std::cin >> o;
    for (int i = 0; i < o; ++i) {
        std::string nom;
        std::string op;
        std::cin >> nom >> op;

        const auto it = actions.find(nom);
        if (it == actions.end()) {
            continue;
        }

        if (it->second == 2 && op == "LIT") {
            std::cout << nom << " LIT UNE SORTIE\n";
        } else if (it->second == 1 && op == "ECRIT") {
            std::cout << nom << " ECRIT UNE ENTREE\n";
        }
    }

    std::cout << "ENTREES " << entrees << '\n';
    std::cout << "SORTIES " << sorties << '\n';
    return 0;
}
