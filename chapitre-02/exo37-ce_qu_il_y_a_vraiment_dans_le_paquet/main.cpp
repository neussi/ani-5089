#include <iostream>
#include <string>

static bool StartsWith(const std::string &s, const std::string &prefix) {
    return s.size() >= prefix.size() && s.compare(0, prefix.size(), prefix) == 0;
}

static bool EndsWith(const std::string &s, const std::string &suffix) {
    return s.size() >= suffix.size() &&
           s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    std::string arch;
    int f = 0;
    if (!(std::cin >> arch >> f)) {
        return 0;
    }

    const std::string wantedPrefix = "lib/" + arch + "/";
    long long total = 0;
    bool signe = false;
    bool abiOui = false;
    int inutile = 0;

    for (int i = 0; i < f; ++i) {
        std::string chemin;
        long long taille = 0;
        std::cin >> chemin >> taille;

        total += taille;

        if (StartsWith(chemin, "META-INF/") &&
            (EndsWith(chemin, ".RSA") || EndsWith(chemin, ".DSA") || EndsWith(chemin, ".EC"))) {
            signe = true;
        }

        if (StartsWith(chemin, "lib/")) {
            if (StartsWith(chemin, wantedPrefix)) {
                abiOui = true;
            } else {
                ++inutile;
            }
        }
    }

    std::cout << total << '\n';
    std::cout << (signe ? "SIGNE" : "NON SIGNE") << '\n';
    std::cout << (abiOui ? "ABI OUI" : "ABI NON") << '\n';
    std::cout << "INUTILE " << inutile << '\n';

    return 0;
}
