#include <iostream>
#include <queue>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }
    std::string dummy;
    std::getline(std::cin, dummy);

    std::unordered_map<std::string, std::vector<std::string>> deps;
    for (int i = 0; i < n; ++i) {
        std::string line;
        std::getline(std::cin, line);
        std::istringstream iss(line);
        std::string mod;
        if (!(iss >> mod)) {
            continue;
        }
        std::string dep;
        while (iss >> dep) {
            deps[mod].push_back(dep);
        }
    }

    int m = 0;
    if (!(std::cin >> m)) {
        return 0;
    }

    std::set<std::string> visited;
    std::queue<std::string> q;
    for (int i = 0; i < m; ++i) {
        std::string mod;
        std::cin >> mod;
        if (visited.insert(mod).second) {
            q.push(mod);
        }
    }

    while (!q.empty()) {
        std::string cur = q.front();
        q.pop();
        auto it = deps.find(cur);
        if (it == deps.end()) {
            continue;
        }
        for (const std::string &d : it->second) {
            if (visited.insert(d).second) {
                q.push(d);
            }
        }
    }

    for (const std::string &mod : visited) {
        std::cout << mod << '\n';
    }

    return 0;
}
