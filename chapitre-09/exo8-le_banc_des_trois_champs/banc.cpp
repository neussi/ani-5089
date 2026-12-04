#include "actions.h"

#include <cstdio>

namespace {

const char *OuiNon(bool v) noexcept {
    return v ? "oui" : "non";
}

} // namespace

int main() {
    constexpr int kToucheG = 0;
    constexpr int kToucheEspace = 1;

    SystemeActions sys;
    const std::size_t actSaisir = sys.DeclarerAction("saisir", kToucheG);
    const std::size_t actTirer = sys.DeclarerAction("tirer", kToucheEspace);
    const std::size_t actMenu = sys.DeclarerAction("menu", SystemeActions::kAucuneTouche);

    std::printf("image | saisir (courant change actif) | tirer (courant change actif) | menu (courant change actif)\n");
    std::printf("------+-------------------------------+------------------------------+----------------------------\n");

    for (int image = 1; image <= 6; ++image) {
        bool touches[SystemeActions::kMaxTouches]{};
        // La premiere action (saisir) est tenue de la deuxieme a la quatrieme image.
        touches[kToucheG] = (image >= 2 && image <= 4);
        // La deuxieme action (tirer) recoit un appui bref a la troisieme image.
        touches[kToucheEspace] = (image == 3);

        sys.Synchroniser(touches);

        const EtatAction &s = sys.LireEtat(actSaisir);
        const EtatAction &t = sys.LireEtat(actTirer);
        const EtatAction &m = sys.LireEtat(actMenu);

        std::printf("  %d   |   %-3s     %-3s    %-3s          |   %-3s     %-3s    %-3s         |   %-3s     %-3s    %-3s\n",
                    image,
                    OuiNon(s.courant), OuiNon(s.change), OuiNon(s.actif),
                    OuiNon(t.courant), OuiNon(t.change), OuiNon(t.actif),
                    OuiNon(m.courant), OuiNon(m.change), OuiNon(m.actif));
    }

    return 0;
}
