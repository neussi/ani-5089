#ifndef ACTIONS_TROIS_CHAMPS_H
#define ACTIONS_TROIS_CHAMPS_H

#include <cstddef>

// Etat d'une action booleenne a trois champs (equivalent de NkXrActionStateBool :
// current / changed / active).
struct EtatAction {
    bool courant = false; // niveau : l'action est-elle enfoncee a cette image ?
    bool change = false;  // front  : courant a-t-il bascule depuis la sync precedente ?
    bool actif = false;   // liaison: une source materielle est-elle liee ?
};

class SystemeActions {
public:
    static constexpr int kAucuneTouche = -1;
    static constexpr std::size_t kMaxActions = 8;
    static constexpr std::size_t kMaxTouches = 16;

    std::size_t DeclarerAction(const char *nom, int toucheLiee) noexcept {
        if (mNbActions >= kMaxActions) {
            return mNbActions;
        }
        const std::size_t id = mNbActions++;
        mNoms[id] = nom;
        mTouches[id] = toucheLiee;
        mEtats[id] = EtatAction{};
        return id;
    }

    // Synchronise toutes les actions une fois par image a partir de l'etat des touches.
    void Synchroniser(const bool touchesEnfoncees[kMaxTouches]) noexcept {
        for (std::size_t i = 0; i < mNbActions; ++i) {
            const int t = mTouches[i];
            const bool estLiee = (t >= 0 && static_cast<std::size_t>(t) < kMaxTouches);
            const bool nouveauCourant = estLiee ? touchesEnfoncees[t] : false;

            mEtats[i].change = (nouveauCourant != mEtats[i].courant);
            mEtats[i].courant = nouveauCourant;
            mEtats[i].actif = estLiee;
        }
    }

    const EtatAction &LireEtat(std::size_t id) const noexcept {
        return mEtats[id];
    }

    const char *Nom(std::size_t id) const noexcept {
        return mNoms[id];
    }

private:
    const char *mNoms[kMaxActions]{};
    int mTouches[kMaxActions]{};
    EtatAction mEtats[kMaxActions]{};
    std::size_t mNbActions = 0;
};

#endif // ACTIONS_TROIS_CHAMPS_H
