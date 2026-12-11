#include "manche.h"

#include <cstdio>

int main() {
    constexpr float kZoneMorte = 0.15f;
    constexpr float kVitesseMax = 2.50f;
    const float valeursManche[6] = { 0.00f, 0.08f, 0.15f, 0.30f, 0.60f, 1.00f };

    std::printf("manche | vitesse seuillee (m/s) | vitesse retiree (m/s)\n");
    std::printf("-------+------------------------+----------------------\n");

    for (float m : valeursManche) {
        const float vSeuil = VitesseSeuillee(m, kZoneMorte, kVitesseMax);
        const float vRetire = VitesseZoneRetiree(m, kZoneMorte, kVitesseMax);
        std::printf(" %.2f  |         %.3f          |        %.3f\n", m, vSeuil, vRetire);
    }

    return 0;
}
