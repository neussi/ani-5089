#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    long long images = 0;
    int n = 0;
    if (!(std::cin >> images >> n)) {
        return 0;
    }

    std::vector<std::uint64_t> valeurs(images > 0 ? static_cast<std::size_t>(images) : 0u, 0u);
    std::vector<bool> present(images > 0 ? static_cast<std::size_t>(images) : 0u, false);
    int posees = 0;

    for (int i = 0; i < n; ++i) {
        std::string cmd;
        std::cin >> cmd;
        if (cmd == "POSE") {
            long long idx = 0;
            std::uint64_t val = 0;
            std::cin >> idx >> val;
            if (idx < 0 || idx >= images) {
                std::cout << "HORS ANNEAU\n";
            } else {
                std::size_t u = static_cast<std::size_t>(idx);
                if (!present[u]) {
                    present[u] = true;
                    ++posees;
                }
                valeurs[u] = val;
            }
        } else if (cmd == "LIT") {
            long long idx = 0;
            std::cin >> idx;
            if (idx < 0 || idx >= images || !present[static_cast<std::size_t>(idx)]) {
                std::cout << "VIDE\n";
            } else {
                std::cout << valeurs[static_cast<std::size_t>(idx)] << '\n';
            }
        }
    }

    std::cout << "POSEES " << posees << '\n';
    return 0;
}
