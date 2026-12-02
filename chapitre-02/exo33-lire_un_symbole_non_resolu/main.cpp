#include <iostream>
#include <set>
#include <string>
#include <utility>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int p = 0;
    if (!(std::cin >> p)) {
        return 0;
    }

    std::vector<std::pair<std::string, std::string>> rules;
    rules.reserve(p);
    for (int i = 0; i < p; ++i) {
        std::string prefix;
        std::string mod;
        std::cin >> prefix >> mod;
        rules.emplace_back(prefix, mod);
    }

    int l = 0;
    if (!(std::cin >> l)) {
        return 0;
    }
    std::string dummy;
    std::getline(std::cin, dummy);

    const std::string marker = "undefined reference to '";
    std::set<std::string> modules;
    int inconnu = 0;

    for (int i = 0; i < l; ++i) {
        std::string line;
        std::getline(std::cin, line);
        std::size_t pos = line.find(marker);
        if (pos == std::string::npos) {
            continue;
        }
        std::size_t start = pos + marker.size();
        std::size_t end = line.find('\'', start);
        if (end == std::string::npos) {
            continue;
        }
        std::string sym = line.substr(start, end - start);

        std::string bestMod;
        std::size_t bestLen = 0;
        for (const auto &rule : rules) {
            const std::string &pref = rule.first;
            if (sym.size() >= pref.size() &&
                sym.compare(0, pref.size(), pref) == 0 &&
                pref.size() > bestLen) {
                bestLen = pref.size();
                bestMod = rule.second;
            }
        }

        if (bestLen > 0) {
            modules.insert(bestMod);
        } else {
            ++inconnu;
        }
    }

    for (const std::string &mod : modules) {
        std::cout << mod << '\n';
    }
    if (inconnu > 0) {
        std::cout << "INCONNU " << inconnu << '\n';
    }

    return 0;
}
