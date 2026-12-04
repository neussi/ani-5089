#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    long long seuil = 0;
    long long maximum = 0;
    int n = 0;
    if (!(std::cin >> seuil >> maximum >> n)) {
        return 0;
    }

    int morts = 0;
    const long long plage = 1000LL - seuil;
    const long long denom = plage * plage;

    for (int i = 0; i < n; ++i) {
        long long val = 0;
        std::cin >> val;
        const long long absVal = (val < 0) ? -val : val;

        if (absVal < seuil) {
            ++morts;
            std::cout << 0 << '\n';
        } else {
            const long long reste = absVal - seuil;
            const long long amplitude = (denom > 0) ? ((maximum * reste * reste) / denom) : 0LL;
            const long long vitesse = (val < 0) ? -amplitude : amplitude;
            std::cout << vitesse << '\n';
        }
    }

    std::cout << "MORTS " << morts << '\n';
    return 0;
}
