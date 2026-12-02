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

    std::unordered_map<std::string, std::set<std::string>> deps;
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
            deps[mod].insert(dep);
        }
    }

    int m = 0;
    if (!(std::cin >> m)) {
        return 0;
    }

    std::set<std::string> nodes;
    std::queue<std::string> q;
    for (int i = 0; i < m; ++i) {
        std::string mod;
        std::cin >> mod;
        if (nodes.insert(mod).second) {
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
            if (nodes.insert(d).second) {
                q.push(d);
            }
        }
    }

    std::unordered_map<std::string, int> indegree;
    for (const std::string &u : nodes) {
        indegree[u] = 0;
    }
    for (const std::string &u : nodes) {
        auto it = deps.find(u);
        if (it != deps.end()) {
            for (const std::string &v : it->second) {
                ++indegree[v];
            }
        }
    }

    std::set<std::string> ready;
    for (const std::string &u : nodes) {
        if (indegree[u] == 0) {
            ready.insert(u);
        }
    }

    std::vector<std::string> order;
    order.reserve(nodes.size());
    while (!ready.empty()) {
        std::string u = *ready.begin();
        ready.erase(ready.begin());
        order.push_back(u);

        auto it = deps.find(u);
        if (it != deps.end()) {
            for (const std::string &v : it->second) {
                if (--indegree[v] == 0) {
                    ready.insert(v);
                }
            }
        }
    }

    if (order.size() != nodes.size()) {
        std::cout << "CYCLE\n";
    } else {
        for (const std::string &u : order) {
            std::cout << u << '\n';
        }
    }

    return 0;
}
