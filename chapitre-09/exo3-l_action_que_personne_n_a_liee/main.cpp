#include <iostream>
#include <set>
#include <string>
#include <utility>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int a = 0;
    if (!(std::cin >> a)) {
        return 0;
    }

    std::vector<std::pair<std::string, std::string>> actions;
    actions.reserve(a > 0 ? a : 0);
    for (int i = 0; i < a; ++i) {
        std::string nom;
        std::string usage;
        std::cin >> nom >> usage;
        actions.emplace_back(nom, usage);
    }

    int l = 0;
    std::cin >> l;
    std::set<std::string> fournis;
    for (int i = 0; i < l; ++i) {
        std::string usage;
        std::cin >> usage;
        fournis.insert(usage);
    }

    int mortes = 0;
    for (const auto &action : actions) {
        if (fournis.count(action.second) > 0) {
            std::cout << action.first << " ACTIVE\n";
        } else {
            std::cout << action.first << " MORTE\n";
            ++mortes;
        }
    }

    std::cout << "MORTES " << mortes << '\n';
    return 0;
}
