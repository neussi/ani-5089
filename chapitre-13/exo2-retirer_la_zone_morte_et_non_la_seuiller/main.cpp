#include <cstdlib>
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    long long zone = 0;
    long long maximum = 0;
    int n = 0;
    if (!(std::cin >> zone >> maximum >> n)) {
        return 0;
    }

    int morts = 0;
    long long ecart = 0;

    for (int i = 0; i < n; ++i) {
        long long manche = 0;
        std::cin >> manche;

        const long long absolue = (manche < 0) ? -manche : manche;
        long long vSeuil = 0;
        long long vRetire = 0;

        if (absolue < zone) {
            ++morts;
        } else {
            const long long magSeuil = static_cast<long long>(
                (static_cast<__int128>(maximum) * absolue) / 1000);
            long long magRetire = 0;
            if (zone >= 1000) {
                magRetire = (absolue >= 1000) ? maximum : 0;
            } else {
                magRetire = static_cast<long long>(
                    (static_cast<__int128>(maximum) * (absolue - zone)) / (1000 - zone));
            }
            vSeuil = (manche < 0) ? -magSeuil : magSeuil;
            vRetire = (manche < 0) ? -magRetire : magRetire;
        }

        const long long diff = vSeuil - vRetire;
        ecart += (diff < 0) ? -diff : diff;

        std::cout << vSeuil << ' ' << vRetire << '\n';
    }

    std::cout << "MORTS " << morts << '\n';
    std::cout << "ECART " << ecart << '\n';
    return 0;
}
