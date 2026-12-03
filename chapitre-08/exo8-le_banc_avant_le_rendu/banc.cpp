#include "chaine.h"

#include <cstdio>

int main() {
    std::printf("=== Banc de la chaine d'echange (sans fenetre, sans GPU) ===\n");

    ChaineEchange chaine;
    bool initOk = chaine.Init(3u);
    std::printf("Init(3) : %s\n", initOk ? "OK" : "REFUSE");
    chaine.SetImageHandle(0u, 1001ull);
    chaine.SetImageHandle(1u, 1002ull);
    chaine.SetImageHandle(2u, 1003ull);

    std::printf("\n--- 6 tours sur un anneau de 3 images ---\n");
    for (int tour = 1; tour <= 6; ++tour) {
        std::uint32_t idx = 99u;
        bool acq = chaine.AcquireImage(idx);
        bool rel = chaine.ReleaseImage();
        std::uint32_t soumise = chaine.GetLastReleasedIndex();
        std::printf("Tour %d : Acquire=%s (index=%u, handle=%llu) -> Release=%s -> DerniereRelachee=%u\n",
                    tour,
                    acq ? "OK" : "REFUSE",
                    idx,
                    static_cast<unsigned long long>(chaine.GetImageHandle(idx)),
                    rel ? "OK" : "REFUSE",
                    soumise);
    }

    std::printf("\n--- Epreuve des trois refus ---\n");

    // 1. Emprunter deux fois de suite
    std::uint32_t idx1 = 0u, idx2 = 0u;
    bool premierEmprunt = chaine.AcquireImage(idx1);
    bool secondEmprunt = chaine.AcquireImage(idx2);
    std::printf("1) Double emprunt : 1er Acquire=%s (index=%u), 2e Acquire=%s\n",
                premierEmprunt ? "OK" : "REFUSE", idx1,
                secondEmprunt ? "OK" : "REFUSE");
    chaine.ReleaseImage();

    // 2. Rendre sans avoir emprunte
    bool renduSansEmprunt = chaine.ReleaseImage();
    std::printf("2) Rendre sans emprunt : Release=%s\n",
                renduSansEmprunt ? "OK" : "REFUSE");

    // 3. Creer une chaine plus grande que le maximum (kMaxImages = 4)
    ChaineEchange tropGrande;
    bool initTropGrand = tropGrande.Init(5u);
    std::printf("3) Chaine trop grande Init(5) (max=%u) : %s\n",
                ChaineEchange::kMaxImages,
                initTropGrand ? "OK" : "REFUSE");

    return 0;
}
