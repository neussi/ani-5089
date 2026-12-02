#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    long long budget = 0;
    int s = 0;
    if (!(std::cin >> budget >> s)) {
        return 0;
    }

    int trompe = 0;
    for (int i = 0; i < s; ++i) {
        std::string nom;
        long long debugUs = 0;
        long long releaseUs = 0;
        std::cin >> nom >> debugUs >> releaseUs;

        long long facteur = (debugUs + releaseUs / 2) / releaseUs;
        std::string statut = (releaseUs <= budget) ? "TIENT" : "DEPASSE";
        if (debugUs > budget && releaseUs <= budget) {
            ++trompe;
        }

        std::cout << nom << ' ' << facteur << ' ' << statut << '\n';
    }

    std::cout << "TROMPE " << trompe << '\n';

    return 0;
}
