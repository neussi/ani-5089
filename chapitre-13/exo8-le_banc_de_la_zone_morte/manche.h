#ifndef MANCHE_ZONE_MORTE_H
#define MANCHE_ZONE_MORTE_H

#include <cmath>

// Traitement fautif (seuillage) : ignore les petites valeurs sans rien retirer,
// ce qui provoque un saut brusque de vitesse des que le manche franchit le seuil.
inline float VitesseSeuillee(float manche, float zoneMorte, float vitesseMax) noexcept {
    const float absolue = std::fabs(manche);
    if (absolue < zoneMorte) {
        return 0.0f;
    }
    const float amplitude = vitesseMax * (absolue > 1.0f ? 1.0f : absolue);
    return (manche < 0.0f) ? -amplitude : amplitude;
}

// Traitement juste (retrait et remise a l'echelle) : retire la zone morte puis
// renormalise sur [0, 1 - zoneMorte] afin que la vitesse reparte continument de zero.
inline float VitesseZoneRetiree(float manche, float zoneMorte, float vitesseMax) noexcept {
    const float absolue = std::fabs(manche);
    if (absolue < zoneMorte) {
        return 0.0f;
    }
    if (zoneMorte >= 1.0f) {
        const float amp = (absolue >= 1.0f) ? vitesseMax : 0.0f;
        return (manche < 0.0f) ? -amp : amp;
    }
    float t = (absolue - zoneMorte) / (1.0f - zoneMorte);
    if (t > 1.0f) {
        t = 1.0f;
    }
    const float amplitude = vitesseMax * t;
    return (manche < 0.0f) ? -amplitude : amplitude;
}

#endif // MANCHE_ZONE_MORTE_H
