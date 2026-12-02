#include <algorithm>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

static void RetirerId(std::vector<std::pair<long long, std::string>> &reg, long long id) {
    reg.erase(std::remove_if(reg.begin(), reg.end(),
                             [id](const auto &item) { return item.first == id; }),
              reg.end());
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }

    std::vector<std::pair<long long, std::string>> reg;
    for (int i = 0; i < n; ++i) {
        std::string cmd;
        std::cin >> cmd;
        if (cmd == "poser") {
            long long id = 0;
            std::string type;
            std::cin >> id >> type;
            RetirerId(reg, id);
            reg.emplace_back(id, type);
        } else if (cmd == "retirer") {
            long long id = 0;
            std::cin >> id;
            RetirerId(reg, id);
        } else if (cmd == "envoyer") {
            std::string type;
            std::cin >> type;
            bool first = true;
            for (const auto &item : reg) {
                if (item.second == type) {
                    if (!first) {
                        std::cout << ' ';
                    }
                    std::cout << item.first;
                    first = false;
                }
            }
            if (first) {
                std::cout << "AUCUN";
            }
            std::cout << '\n';
        }
    }

    return 0;
}
