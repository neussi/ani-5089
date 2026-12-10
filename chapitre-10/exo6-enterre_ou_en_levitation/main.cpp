#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    long long hauteur = 0;
    int n = 0;
    if (!(std::cin >> hauteur >> n)) {
        return 0;
    }

    int decalees = 0;

    for (int i = 0; i < n; ++i) {
        std::string nom;
        std::string espacePose;
        std::string espaceCouche;
        std::cin >> nom >> espacePose >> espaceCouche;

        long long decalage = 0;
        const char *verdict = "OK";

        if (espacePose != espaceCouche) {
            ++decalees;
            if (espacePose == "STAGE" && espaceCouche == "LOCAL") {
                decalage = hauteur;
                verdict = "LEVITATION";
            } else {
                decalage = -hauteur;
                verdict = "ENTERRE";
            }
        }

        std::cout << nom << ' ' << decalage << ' ' << verdict << '\n';
    }

    std::cout << "DECALEES " << decalees << '\n';
    return 0;
}
