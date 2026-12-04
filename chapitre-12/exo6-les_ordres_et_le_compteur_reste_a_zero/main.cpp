#include <algorithm>
#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }

    long long economises = 0;
    int suspectes = 0;

    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long objets = 0;
        long long groupes = 0;
        long long elimines = 0;
        std::cin >> nom >> objets >> groupes >> elimines;

        const long long restants = std::max(0LL, objets - elimines);
        const long long ordresSans = restants * 2;
        const long long groupesEmployes = std::min(std::max(0LL, groupes), restants);
        const long long ordresAvec = groupesEmployes * 2;

        const bool aabbAbsentes = (elimines == 0);
        if (aabbAbsentes) {
            ++suspectes;
        }
        economises += (ordresSans - ordresAvec);

        std::cout << nom << ' ' << restants << ' ' << ordresSans << ' ' << ordresAvec << ' '
                  << (aabbAbsentes ? "AABB ABSENTES" : "OK") << '\n';
    }

    std::cout << "ECONOMISES " << economises << '\n';
    std::cout << "SUSPECTES " << suspectes << '\n';
    return 0;
}
