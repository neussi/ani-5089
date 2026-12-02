#include <iostream>
#include <sstream>
#include <string>
#include <unordered_set>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }
    std::string dummy;
    std::getline(std::cin, dummy);

    for (int i = 0; i < n; ++i) {
        std::string line;
        std::getline(std::cin, line);
        std::istringstream iss(line);
        std::unordered_set<std::string> keys;
        std::string tok;
        while (iss >> tok) {
            if (tok != "rien") {
                keys.insert(tok);
            }
        }

        int avance = 0;
        if (keys.count("W") || keys.count("Z")) {
            avance += 1;
        }
        if (keys.count("S")) {
            avance -= 1;
        }

        int cote = 0;
        if (keys.count("D")) {
            cote += 1;
        }
        if (keys.count("A") || keys.count("Q")) {
            cote -= 1;
        }

        std::cout << avance << ' ' << cote << '\n';
    }

    return 0;
}
