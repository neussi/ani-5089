#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }

    enum Etat { kRepos = 0, kAttendue = 1, kCommencee = 2 };
    Etat etat = kRepos;
    int fautes = 0;
    int bloque = 0;

    for (int i = 1; i <= n; ++i) {
        std::string geste;
        std::cin >> geste;

        const char *verdict = "OK";
        if (geste == "ATTEND") {
            if (etat == kRepos) {
                etat = kAttendue;
            } else if (etat == kAttendue) {
                verdict = "DEJA ATTENDUE";
                ++fautes;
            } else {
                verdict = "TRAME EN COURS";
                ++fautes;
                if (bloque == 0) {
                    bloque = i;
                }
            }
        } else if (geste == "COMMENCE") {
            if (etat == kAttendue) {
                etat = kCommencee;
            } else if (etat == kRepos) {
                verdict = "PAS ATTENDUE";
                ++fautes;
            } else {
                verdict = "DEJA COMMENCEE";
                ++fautes;
            }
        } else if (geste == "FINIT") {
            if (etat == kCommencee) {
                etat = kRepos;
            } else {
                verdict = "PAS COMMENCEE";
                ++fautes;
            }
        }

        std::cout << i << ' ' << geste << ' ' << verdict << '\n';
    }

    std::cout << "FAUTES " << fautes << '\n';
    std::cout << "BLOQUE " << bloque << '\n';
    return 0;
}
