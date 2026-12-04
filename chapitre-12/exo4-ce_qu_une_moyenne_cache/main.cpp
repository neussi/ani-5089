#include <algorithm>
#include <iostream>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    long long budget = 0;
    int n = 0;
    if (!(std::cin >> budget >> n)) {
        return 0;
    }

    if (n <= 0) {
        std::cout << "MOYENNE 0\n";
        std::cout << "MEDIANE 0\n";
        std::cout << "MAXIMUM 0\n";
        std::cout << "DEPASSEMENTS 0\n";
        std::cout << "PIRE SUITE 0\n";
        return 0;
    }

    std::vector<long long> durees(static_cast<std::size_t>(n));
    __int128 somme = 0;
    long long maximum = 0;
    int depassements = 0;
    int suiteCourante = 0;
    int pireSuite = 0;

    for (int i = 0; i < n; ++i) {
        long long d = 0;
        std::cin >> d;
        durees[static_cast<std::size_t>(i)] = d;
        somme += d;
        if (i == 0 || d > maximum) {
            maximum = d;
        }
        if (d > budget) {
            ++depassements;
            ++suiteCourante;
            if (suiteCourante > pireSuite) {
                pireSuite = suiteCourante;
            }
        } else {
            suiteCourante = 0;
        }
    }

    const long long moyenne = static_cast<long long>(somme / n);

    std::vector<long long> triees = durees;
    std::sort(triees.begin(), triees.end());

    long long mediane = 0;
    if (n % 2 == 1) {
        mediane = triees[static_cast<std::size_t>(n / 2)];
    } else {
        const __int128 deuxMilieu = static_cast<__int128>(triees[static_cast<std::size_t>(n / 2 - 1)])
                                  + static_cast<__int128>(triees[static_cast<std::size_t>(n / 2)]);
        mediane = static_cast<long long>(deuxMilieu / 2);
    }

    std::cout << "MOYENNE " << moyenne << '\n';
    std::cout << "MEDIANE " << mediane << '\n';
    std::cout << "MAXIMUM " << maximum << '\n';
    std::cout << "DEPASSEMENTS " << depassements << '\n';
    std::cout << "PIRE SUITE " << pireSuite << '\n';
    return 0;
}
