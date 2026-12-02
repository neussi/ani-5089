#include "NKEvent/NkEventState.h"
#include "NKEvent/NkMouseEvent.h"
#include "NKTime/NkChrono.h"

#include <cstdio>

using namespace nkentseu;

// Accumulateur correct : ajoute sur l'evenement brut, consomme et remet a zero a chaque image.
struct AccumulateurSouris {
    int32 accX = 0;
    int32 accY = 0;

    void SurEvenementBrut(int32 rdx, int32 rdy) noexcept {
        accX += rdx;
        accY += rdy;
    }

    void ConsommerImage(int32 &outDx, int32 &outDy) noexcept {
        outDx = accX;
        outDy = accY;
        accX = 0;
        accY = 0;
    }
};

int main() {
    // Reproduction sur la structure reelle du moteur (NkMouseInputState dans NkEventState.h) :
    // OnRaw(rdx, rdy) ecrase rawDeltaX/rawDeltaY et BeginFrame() ne les remet pas a zero.
    const int32 sequence[10][2][2] = {
        { { 12, -3 }, { 18, -4 } }, // image 1 : deux evenements bruts rapides
        { { 25, 6 },  { 14, 2 } },  // image 2 : mouvement rapide
        { { 5, 1 },   { 0, 0 } },   // image 3 : ralentissement
        { { 0, 0 },   { 0, 0 } },   // image 4 : souris arretee
        { { 0, 0 },   { 0, 0 } },   // image 5 : souris immobile
        { { 0, 0 },   { 0, 0 } },   // image 6 : souris immobile
        { { -15, 4 }, { -9, 3 } },  // image 7 : retour rapide
        { { -3, 1 },  { 0, 0 } },   // image 8 : fin de mouvement
        { { 0, 0 },   { 0, 0 } },   // image 9 : souris arretee
        { { 0, 0 },   { 0, 0 } },   // image 10 : souris immobile
    };

    NkMouseInputState etatMoteur;
    AccumulateurSouris acc;

    std::FILE *fAvant = std::fopen("avant.txt", "w");
    std::FILE *fApres = std::fopen("apres.txt", "w");
    if (!fAvant || !fApres) {
        if (fAvant) std::fclose(fAvant);
        if (fApres) std::fclose(fApres);
        return 1;
    }

    for (int frame = 0; frame < 10; ++frame) {
        etatMoteur.BeginFrame();
        for (int ev = 0; ev < 2; ++ev) {
            const int32 rdx = sequence[frame][ev][0];
            const int32 rdy = sequence[frame][ev][1];
            if (rdx != 0 || rdy != 0) {
                etatMoteur.OnRaw(rdx, rdy);
                acc.SurEvenementBrut(rdx, rdy);
            }
        }

        // Avant : lecture directe de rawDeltaX / rawDeltaY du moteur
        std::fprintf(fAvant, "%d %d\n", etatMoteur.rawDeltaX, etatMoteur.rawDeltaY);

        // Apres : lecture de l'accumulateur puis remise a zero
        int32 dx = 0, dy = 0;
        acc.ConsommerImage(dx, dy);
        std::fprintf(fApres, "%d %d\n", dx, dy);
    }

    std::fclose(fAvant);
    std::fclose(fApres);
    return 0;
}
