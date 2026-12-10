#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }

    int diagnostiques = 0;
    int inconnus = 0;

    for (int i = 0; i < n; ++i) {
        std::string symptome;
        std::cin >> symptome;

        const char *cause = nullptr;
        if (symptome == "BLOQUE_AU_WAIT") {
            cause = "FIN DE TRAME";
        } else if (symptome == "PAS_DE_REPRISE") {
            cause = "FIN SANS RENDU";
        } else if (symptome == "OEIL_NOIR") {
            cause = "CHAINE MANQUANTE";
        } else if (symptome == "TREMBLEMENT") {
            cause = "MAUVAIS INSTANT";
        } else if (symptome == "CORRECTION_DE_TRAVERS") {
            cause = "POSE FRAICHE";
        } else if (symptome == "SCENE_DECALEE") {
            cause = "MAUVAIS ESPACE";
        }

        if (cause != nullptr) {
            ++diagnostiques;
            std::cout << symptome << ' ' << cause << '\n';
        } else {
            ++inconnus;
            std::cout << symptome << " INCONNU\n";
        }
    }

    std::cout << "DIAGNOSTIQUES " << diagnostiques << '\n';
    std::cout << "INCONNUS " << inconnus << '\n';
    return 0;
}
