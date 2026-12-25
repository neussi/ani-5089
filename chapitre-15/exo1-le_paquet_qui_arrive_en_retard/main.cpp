#include <iostream>
#include <string>
#include <unordered_map>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }

    std::unordered_map<std::string, long long> dernierApplique;
    int appliques = 0;
    int jetes = 0;

    for (int i = 1; i <= n; ++i) {
        std::string expediteur;
        long long numero = 0;
        std::cin >> expediteur >> numero;

        long long &dernier = dernierApplique[expediteur];
        if (numero > dernier) {
            dernier = numero;
            ++appliques;
            std::cout << i << ' ' << expediteur << ' ' << numero
                      << " APPLIQUE\n";
        } else {
            ++jetes;
            std::cout << i << ' ' << expediteur << ' ' << numero
                      << " JETE\n";
        }
    }

    std::cout << "APPLIQUES " << appliques << '\n';
    std::cout << "JETES " << jetes << '\n';
    return 0;
}
