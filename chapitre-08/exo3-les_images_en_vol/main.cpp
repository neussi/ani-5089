#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    long long vol = 0;
    int n = 0;
    if (!(std::cin >> vol >> n)) {
        return 0;
    }

    long long en_vol = 0;
    int bloque = 0;

    for (int tour = 1; tour <= n; ++tour) {
        std::string cmd;
        std::cin >> cmd;

        std::string verdict = "PASSE";
        if (cmd == "SOUMET") {
            if (en_vol >= vol) {
                verdict = "ATTEND";
                if (bloque == 0) {
                    bloque = tour;
                }
            } else {
                ++en_vol;
            }
        } else if (cmd == "FINI") {
            if (en_vol > 0) {
                --en_vol;
            }
        }

        std::cout << tour << ' ' << cmd << ' ' << en_vol << ' ' << verdict << '\n';
    }

    std::cout << "BLOQUE " << bloque << '\n';
    return 0;
}
