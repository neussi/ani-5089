#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    long long densite = 0;
    int n = 0;
    if (!(std::cin >> densite >> n)) {
        return 0;
    }

    int nbLisibles = 0;
    int nbIllisibles = 0;

    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long hauteur = 0;
        long long distance = 0;
        std::cin >> nom >> hauteur >> distance;

        long long angle = 0;
        long long pixels = 0;
        long long hauteurMin = 0;
        const char *verdict = "ILLISIBLE";

        if (distance == 0) {
            angle = 0;
            pixels = 0;
            hauteurMin = 0;
            verdict = "ILLISIBLE";
            ++nbIllisibles;
        } else {
            angle = (hauteur * 5700LL) / distance;
            pixels = (densite * angle) / 100LL;
            hauteurMin = distance / 57LL;

            if (pixels < 10LL) {
                verdict = "ILLISIBLE";
                ++nbIllisibles;
            } else if (pixels <= 19LL) {
                verdict = "PENIBLE";
            } else {
                verdict = "LISIBLE";
                ++nbLisibles;
            }
        }

        std::cout << nom << ' ' << angle << ' ' << pixels << ' ' << hauteurMin << ' ' << verdict << '\n';
    }

    std::cout << "LISIBLES " << nbLisibles << '\n';
    std::cout << "ILLISIBLES " << nbIllisibles << '\n';
    return 0;
}
