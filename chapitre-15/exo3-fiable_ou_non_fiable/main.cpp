#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }

    int fautes = 0;
    int correctes = 0;

    for (int i = 0; i < n; ++i) {
        std::string donnee;
        std::string canal;
        std::cin >> donnee >> canal;

        std::string nature = "INCONNUE";
        if (donnee == "POSE_TETE" || donnee == "POSE_MAINS") {
            nature = "ETAT";
        } else if (donnee == "OBJET_PRIS" || donnee == "MUR_POSE" ||
                   donnee == "ARRIVEE") {
            nature = "EVENEMENT";
        }

        std::string verdict = "INCONNU";
        if (nature == "ETAT") {
            if (canal == "FIABLE") {
                verdict = "TROP CHER";
                ++fautes;
            } else {
                verdict = "OK";
                ++correctes;
            }
        } else if (nature == "EVENEMENT") {
            if (canal == "NON_FIABLE") {
                verdict = "PERDU UN JOUR";
                ++fautes;
            } else {
                verdict = "OK";
                ++correctes;
            }
        }

        std::cout << donnee << ' ' << nature << ' ' << verdict << '\n';
    }

    std::cout << "FAUTES " << fautes << '\n';
    std::cout << "CORRECTES " << correctes << '\n';
    return 0;
}
