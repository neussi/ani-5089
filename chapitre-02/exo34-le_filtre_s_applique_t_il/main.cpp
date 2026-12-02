#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int v = 0;
    if (!(std::cin >> v)) {
        return 0;
    }

    std::unordered_map<std::string, std::string> env;
    for (int i = 0; i < v; ++i) {
        std::string kv;
        std::cin >> kv;
        std::size_t eq = kv.find('=');
        if (eq != std::string::npos) {
            env[kv.substr(0, eq)] = kv.substr(eq + 1);
        }
    }

    int f = 0;
    if (!(std::cin >> f)) {
        return 0;
    }
    std::string dummy;
    std::getline(std::cin, dummy);

    for (int i = 0; i < f; ++i) {
        std::string line;
        std::getline(std::cin, line);
        std::istringstream iss(line);
        std::string tok;
        bool ok = true;
        while (iss >> tok) {
            if (tok == "&&") {
                continue;
            }
            bool neg = false;
            if (!tok.empty() && tok[0] == '!') {
                neg = true;
                tok = tok.substr(1);
            }
            std::size_t eq = tok.find('=');
            bool match = false;
            if (eq != std::string::npos) {
                std::string key = tok.substr(0, eq);
                std::string val = tok.substr(eq + 1);
                auto it = env.find(key);
                if (it != env.end() && it->second == val) {
                    match = true;
                }
            }
            if (neg) {
                match = !match;
            }
            if (!match) {
                ok = false;
            }
        }
        std::cout << (ok ? "OUI" : "NON") << '\n';
    }

    return 0;
}
