#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    long long tailleSalle = 0;
    int n = 0;
    if (!(std::cin >> tailleSalle >> n)) {
        return 0;
    }

    int fautes = 0;
    int correctes = 0;
    const long long porteeMax = 5LL * tailleSalle;

    for (int i = 0; i < n; ++i) {
        std::string son;
        int spatialise = 0;
        long long portee = 0;
        std::cin >> son >> spatialise >> portee;

        int doitSpatialiser = -1;
        if (son == "PORTE_QUI_GRINCE" || son == "PAS_DANS_LE_COULOIR" || son == "PLUIE") {
            doitSpatialiser = 1;
        } else if (son == "MUSIQUE_AMBIANCE" || son == "CLIC_INTERFACE" || son == "VOIX_NARRATION") {
            doitSpatialiser = 0;
        }

        const char *verdict = "INCONNU";
        if (doitSpatialiser == -1) {
            verdict = "INCONNU";
        } else if (doitSpatialiser == 1 && spatialise == 0) {
            verdict = "A SPATIALISER";
            ++fautes;
        } else if (doitSpatialiser == 0 && spatialise != 0) {
            verdict = "SPATIALISE A TORT";
            ++fautes;
        } else if (doitSpatialiser == 1 && portee > porteeMax) {
            verdict = "PORTEE TROP GRANDE";
            ++fautes;
        } else {
            verdict = "OK";
            ++correctes;
        }

        std::cout << son << ' ' << verdict << '\n';
    }

    std::cout << "FAUTES " << fautes << '\n';
    std::cout << "CORRECTES " << correctes << '\n';
    return 0;
}
