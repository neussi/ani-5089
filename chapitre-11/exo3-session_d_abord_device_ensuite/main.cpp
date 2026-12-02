#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }

    bool session_existe = false;
    bool exigences_demandees = false;
    bool device_existe = false;
    bool device_complet = false;

    int fautes = 0;
    int repli = 0;

    for (int i = 1; i <= n; ++i) {
        std::string geste;
        std::cin >> geste;

        std::string verdict;
        if (geste == "SESSION") {
            if (session_existe) {
                verdict = "DEJA CREEE";
                ++fautes;
            } else {
                session_existe = true;
                verdict = "OK";
            }
        } else if (geste == "EXIGENCES") {
            if (!session_existe) {
                verdict = "PAS DE SESSION";
                ++fautes;
            } else {
                exigences_demandees = true;
                verdict = "OK";
            }
        } else if (geste == "DEVICE") {
            if (device_existe) {
                verdict = "DEJA CREE";
                ++fautes;
            } else if (!session_existe) {
                verdict = "SANS SESSION";
                ++fautes;
            } else if (!exigences_demandees) {
                device_existe = true;
                device_complet = false;
                verdict = "EXIGENCES IGNOREES";
                ++fautes;
            } else {
                device_existe = true;
                device_complet = true;
                verdict = "OK";
            }
        } else if (geste == "LIER") {
            if (!device_existe) {
                verdict = "PAS DE DEVICE";
                ++fautes;
            } else if (!device_complet) {
                verdict = "LIAISON ECHOUE";
                ++fautes;
                repli = 1;
            } else {
                verdict = "OK";
            }
        }

        std::cout << i << ' ' << geste << ' ' << verdict << '\n';
    }

    std::cout << "FAUTES " << fautes << '\n';
    std::cout << "REPLI " << repli << '\n';

    return 0;
}
