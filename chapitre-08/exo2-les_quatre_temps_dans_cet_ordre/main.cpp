#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }

    bool acquise = false;
    bool attend_soumission = false;
    int fautes = 0;

    for (int tour = 1; tour <= n; ++tour) {
        std::string appel;
        std::cin >> appel;

        std::string verdict = "OK";
        if (appel == "ACQUIERT") {
            if (acquise) {
                verdict = "DEJA ACQUISE";
                ++fautes;
            } else {
                acquise = true;
            }
        } else if (appel == "DESSINE") {
            if (!acquise) {
                verdict = "PAS ACQUISE";
                ++fautes;
            }
        } else if (appel == "REND") {
            if (!acquise) {
                verdict = "RIEN ACQUIS";
                ++fautes;
            } else {
                acquise = false;
                attend_soumission = true;
            }
        } else if (appel == "SOUMET") {
            if (!attend_soumission) {
                verdict = "PAS RENDUE";
                ++fautes;
            } else {
                attend_soumission = false;
            }
        }

        std::cout << tour << ' ' << appel << ' ' << verdict << '\n';
    }

    std::cout << "FAUTES " << fautes << '\n';
    return 0;
}
