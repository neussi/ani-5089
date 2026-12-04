#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    long long refLargeur = 0;
    long long refHauteur = 0;
    long long refYeux = 0;
    long long refHertz = 0;
    int n = 0;
    if (!(std::cin >> refLargeur >> refHauteur >> refYeux >> refHertz >> n)) {
        return 0;
    }

    const __int128 debitRef128 = static_cast<__int128>(refLargeur) * refHauteur * refYeux * refHertz;
    const long long debitRef = static_cast<long long>(debitRef128);
    int plusLourds = 0;

    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long largeur = 0;
        long long hauteur = 0;
        long long yeux = 0;
        long long hertz = 0;
        std::cin >> nom >> largeur >> hauteur >> yeux >> hertz;

        const __int128 debit128 = static_cast<__int128>(largeur) * hauteur * yeux * hertz;
        const long long debit = static_cast<long long>(debit128);
        const long long rapport = (debitRef128 == 0)
            ? 0LL
            : static_cast<long long>((debit128 * 100) / debitRef128);

        if (rapport >= 200) {
            ++plusLourds;
        }

        std::cout << nom << ' ' << debit << ' ' << rapport << '\n';
    }

    std::cout << "REFERENCE " << debitRef << '\n';
    std::cout << "PLUS LOURDS " << plusLourds << '\n';
    return 0;
}
