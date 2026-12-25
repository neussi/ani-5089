#include <iostream>
#include <string>
#include <unordered_set>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    std::string moi;
    int n = 0;
    if (!(std::cin >> moi >> n)) {
        return 0;
    }

    std::unordered_set<std::string> vus;
    int participants = 0;
    int mesPaquets = 0;

    for (int i = 0; i < n; ++i) {
        std::string expediteur;
        std::cin >> expediteur;

        if (expediteur == moi) {
            ++mesPaquets;
            std::cout << expediteur << " MOI\n";
        } else if (vus.insert(expediteur).second) {
            ++participants;
            std::cout << expediteur << " DESSINE\n";
        } else {
            std::cout << expediteur << " DEJA VU\n";
        }
    }

    std::cout << "PARTICIPANTS " << participants << '\n';
    std::cout << "CUBES " << (participants * 3) << '\n';
    std::cout << "MES PAQUETS " << mesPaquets << '\n';
    return 0;
}
