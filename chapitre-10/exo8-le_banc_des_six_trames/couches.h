#ifndef COUCHES_PROJECTION_H
#define COUCHES_PROJECTION_H

#include <cstdint>

enum class EspaceReference : std::uint8_t {
    STAGE = 0,
    LOCAL = 1,
    VIEW  = 2
};

struct Pose3D {
    float x = 0.0f;
    float y = 1.70f;
    float z = 0.0f;
    float lacetDeg = 0.0f;
};

struct ChampVision {
    float gaucheRad = -0.78f;
    float droiteRad =  0.78f;
    float hautRad   =  0.78f;
    float basRad    = -0.78f;
};

class AnneauImages {
public:
    explicit AnneauImages(std::uint32_t capacite = 3u) noexcept
        : mCapacite(capacite) {}

    bool AcquireImage(std::uint32_t &indexOut) noexcept {
        if (mAcquise || mCapacite == 0u) {
            return false;
        }
        indexOut = mProchaine;
        mAcquise = true;
        return true;
    }

    bool ReleaseImage() noexcept {
        if (!mAcquise) {
            return false;
        }
        mProchaine = (mProchaine + 1u) % mCapacite;
        mAcquise = false;
        return true;
    }

    bool IsAcquired() const noexcept { return mAcquise; }

private:
    std::uint32_t mCapacite = 3u;
    std::uint32_t mProchaine = 0u;
    bool mAcquise = false;
};

// Une vue de la couche de projection (un oeil) : pose + FOV du rendu + image relachee.
struct VueCoucheProjection {
    Pose3D pose{};
    ChampVision fov{};
    AnneauImages *chaine = nullptr;
    std::uint32_t indexImage = 0u;
};

// Couche de projection stereo : l'espace de reference et une vue par oeil.
struct CoucheProjection {
    static constexpr std::uint32_t kNbYeux = 2u;
    EspaceReference espace = EspaceReference::STAGE;
    VueCoucheProjection vues[kNbYeux]{};
};

struct FinDeTrameInfo {
    std::int64_t instantAffichageNs = 0;
    const CoucheProjection *projection = nullptr;
};

#endif // COUCHES_PROJECTION_H
