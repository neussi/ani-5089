#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    long long octetsPose = 0;
    long long posesParPersonne = 0;
    long long entete = 0;
    int n = 0;
    if (!(std::cin >> octetsPose >> posesParPersonne >> entete >> n)) {
        return 0;
    }

    const long long poids = octetsPose * posesParPersonne + entete;
    long long maximum = 0;
    long long minimum = 0;

    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long personnes = 0;
        long long cadence = 0;
        std::cin >> nom >> personnes >> cadence;

        const long long debit = poids * personnes * cadence;
        const long long centiemesKo = (debit * 100) / 1024;

        if (i == 0) {
            maximum = debit;
            minimum = debit;
        } else {
            if (debit > maximum) {
                maximum = debit;
            }
            if (debit < minimum) {
                minimum = debit;
            }
        }

        std::cout << nom << ' ' << poids << ' ' << debit << ' '
                  << centiemesKo << '\n';
    }

    long long rapport = 0;
    if (n > 0 && minimum > 0) {
        rapport = (maximum * 100) / minimum;
    }

    std::cout << "MAXIMUM " << maximum << '\n';
    std::cout << "RAPPORT " << rapport << '\n';
    return 0;
}
