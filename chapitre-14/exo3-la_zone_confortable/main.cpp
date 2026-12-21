#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }

    int confortables = 0;
    int tropPres = 0;

    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long distance = 0;
        long long caracteres = 0;
        std::cin >> nom >> distance >> caracteres;

        const char *verdict = "OK";
        if (distance < 750LL) {
            verdict = "TROP PRES";
            ++tropPres;
        } else if (distance > 3000LL) {
            verdict = "TROP LOIN";
        } else if (caracteres > 100LL) {
            verdict = "TROP DENSE";
        } else {
            verdict = "OK";
            ++confortables;
        }

        std::cout << nom << ' ' << verdict << '\n';
    }

    std::cout << "CONFORTABLES " << confortables << '\n';
    std::cout << "TROP PRES " << tropPres << '\n';
    return 0;
}
