#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }

    long long mono = 0;
    long long stereo = 0;

    for (int i = 0; i < n; ++i) {
        std::string poste;
        long long cout = 0;
        int depend = 0;
        std::cin >> poste >> cout >> depend;

        const long long coutStereo = (depend == 1) ? (cout * 2) : cout;
        mono += cout;
        stereo += coutStereo;

        std::cout << poste << ' ' << coutStereo << '\n';
    }

    const long long fautif = mono * 2;
    const long long gaspille = fautif - stereo;

    std::cout << "MONO " << mono << '\n';
    std::cout << "STEREO " << stereo << '\n';
    std::cout << "FAUTIF " << fautif << '\n';
    std::cout << "GASPILLE " << gaspille << '\n';
    return 0;
}
