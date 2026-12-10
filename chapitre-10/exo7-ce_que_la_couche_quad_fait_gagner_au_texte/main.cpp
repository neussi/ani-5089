#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    long long rendu = 0;
    long long deformation = 0;
    long long reprojection = 0;
    long long seuil = 0;
    int n = 0;
    if (!(std::cin >> rendu >> deformation >> reprojection >> seuil >> n)) {
        return 0;
    }

    int gagnes = 0;
    int perdus = 0;

    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long pixels = 0;
        std::cin >> nom >> pixels;

        const long long etape1 = (pixels * rendu) / 1000;
        const long long etape2 = (etape1 * deformation) / 1000;
        const long long hauteurScene = (etape2 * reprojection) / 1000;
        const long long hauteurQuad = pixels;

        const bool lisibleScene = (hauteurScene >= seuil);
        const bool lisibleQuad = (hauteurQuad >= seuil);

        if (!lisibleScene && lisibleQuad) {
            ++gagnes;
        }
        if (lisibleScene && !lisibleQuad) {
            ++perdus;
        }

        std::cout << nom << ' ' << hauteurScene << ' ' << hauteurQuad << ' '
                  << (lisibleScene ? "LISIBLE" : "FLOU") << ' '
                  << (lisibleQuad ? "LISIBLE" : "FLOU") << '\n';
    }

    std::cout << "GAGNES " << gagnes << '\n';
    std::cout << "PERDUS " << perdus << '\n';
    return 0;
}
