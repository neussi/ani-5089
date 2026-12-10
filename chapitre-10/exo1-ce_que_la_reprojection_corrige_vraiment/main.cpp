#include <cstdlib>
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }

    int justes = 0;
    int pires = 0;

    for (int i = 0; i < n; ++i) {
        long long rendu = 0;
        long long reel = 0;
        long long soumis = 0;
        std::cin >> rendu >> reel >> soumis;

        const long long sans = rendu - reel;
        const long long avec = rendu - soumis;
        const long long absSans = (sans < 0) ? -sans : sans;
        const long long absAvec = (avec < 0) ? -avec : avec;

        const char *verdict = nullptr;
        if (avec == 0) {
            verdict = "JUSTE";
            ++justes;
        } else if (absAvec < absSans) {
            verdict = "PARTIEL";
        } else if (absAvec == absSans) {
            verdict = "SANS EFFET";
        } else {
            verdict = "PIRE";
            ++pires;
        }

        std::cout << "SANS " << sans << " AVEC " << avec << ' ' << verdict << '\n';
    }

    std::cout << "JUSTES " << justes << '\n';
    std::cout << "PIRES " << pires << '\n';
    return 0;
}
