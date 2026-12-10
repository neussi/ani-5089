#include "couches.h"

#include <cstdio>

namespace {

class SessionBanc {
public:
    bool WaitFrame(int numeroTrame, bool &shouldRenderOut, std::int64_t &instantPreditNsOut) noexcept {
        if (mTrameOuverte) {
            return false;
        }
        // Les trames 3 et 4 simulent le casque pose (aucun rendu).
        shouldRenderOut = !(numeroTrame == 3 || numeroTrame == 4);
        instantPreditNsOut = static_cast<std::int64_t>(numeroTrame) * 13888889LL;
        return true;
    }

    bool BeginFrame() noexcept {
        if (mTrameOuverte) {
            return false;
        }
        mTrameOuverte = true;
        return true;
    }

    bool EndFrame(const FinDeTrameInfo &info) noexcept {
        if (!mTrameOuverte) {
            return false;
        }
        if (info.projection != nullptr) {
            for (std::uint32_t e = 0u; e < CoucheProjection::kNbYeux; ++e) {
                const AnneauImages *sc = info.projection->vues[e].chaine;
                if (sc == nullptr || sc->IsAcquired()) {
                    mTrameOuverte = false;
                    return false;
                }
            }
        }
        mTrameOuverte = false;
        ++mFinsComptees;
        return true;
    }

    std::uint32_t FinsComptees() const noexcept { return mFinsComptees; }

private:
    bool mTrameOuverte = false;
    std::uint32_t mFinsComptees = 0u;
};

} // namespace

int main() {
    SessionBanc session;
    AnneauImages chainesOeil[CoucheProjection::kNbYeux] = {
        AnneauImages(3u),
        AnneauImages(3u)
    };

    std::printf("image | on rend | couches soumises | index d'image | lacet tete (deg) | fin de trame\n");
    std::printf("------+---------+------------------+---------------+------------------+-------------\n");

    for (int trame = 1; trame <= 6; ++trame) {
        // La tete tourne d'un degre par trame.
        const float lacetDeg = static_cast<float>(trame);

        bool shouldRender = false;
        std::int64_t instantPreditNs = 0;
        if (!session.WaitFrame(trame, shouldRender, instantPreditNs)) {
            return 1;
        }
        if (!session.BeginFrame()) {
            return 1;
        }

        CoucheProjection couche{};
        couche.espace = EspaceReference::STAGE;

        FinDeTrameInfo finInfo{};
        finInfo.instantAffichageNs = instantPreditNs;
        finInfo.projection = nullptr;

        std::uint32_t indexEmprunte = 0u;
        int couchesSoumises = 0;

        if (shouldRender) {
            for (std::uint32_t e = 0u; e < CoucheProjection::kNbYeux; ++e) {
                std::uint32_t idxOeil = 0u;
                chainesOeil[e].AcquireImage(idxOeil);

                Pose3D poseOeil{};
                poseOeil.x = (e == 0u) ? -0.0315f : 0.0315f;
                poseOeil.y = 1.70f;
                poseOeil.z = 0.0f;
                poseOeil.lacetDeg = lacetDeg;

                // Dessin de l'oeil e dans l'image idxOeil, puis relachement avant soumission.
                chainesOeil[e].ReleaseImage();

                couche.vues[e].pose = poseOeil;
                couche.vues[e].chaine = &chainesOeil[e];
                couche.vues[e].indexImage = idxOeil;
                if (e == 0u) {
                    indexEmprunte = idxOeil;
                }
            }
            finInfo.projection = &couche;
            couchesSoumises = 1;
        }

        // Fin de trame appelee HORS du test de rendu, y compris aux trames 3 et 4.
        const bool finOk = session.EndFrame(finInfo);

        if (shouldRender) {
            std::printf("  %d   |   oui   |        %d         |       %u       |       %.1f        |     %s\n",
                        trame, couchesSoumises, indexEmprunte, lacetDeg, finOk ? "oui" : "non");
        } else {
            std::printf("  %d   |   non   |        %d         |       -       |       %.1f        |     %s\n",
                        trame, couchesSoumises, lacetDeg, finOk ? "oui" : "non");
        }
    }

    return 0;
}
