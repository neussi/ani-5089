#ifndef CHAINE_D_ECHANGE_H
#define CHAINE_D_ECHANGE_H

#include <cstdint>

class ChaineEchange {
public:
    static constexpr std::uint32_t kMaxImages = 4u;

    bool Init(std::uint32_t imageCount) noexcept {
        if (imageCount == 0u || imageCount > kMaxImages) {
            return false;
        }
        mImageCount = imageCount;
        mNextImage = 0u;
        mAcquired = false;
        for (std::uint32_t i = 0u; i < kMaxImages; ++i) {
            mHandles[i] = 0u;
        }
        return true;
    }

    void SetImageHandle(std::uint32_t index, std::uint64_t handle) noexcept {
        if (index < mImageCount) {
            mHandles[index] = handle;
        }
    }

    std::uint64_t GetImageHandle(std::uint32_t index) const noexcept {
        return (index < mImageCount) ? mHandles[index] : 0u;
    }

    // Refuse le double emprunt
    bool AcquireImage(std::uint32_t &outIndex) noexcept {
        if (mAcquired || mImageCount == 0u) {
            return false;
        }
        outIndex = mNextImage;
        mAcquired = true;
        return true;
    }

    // Refuse le rendu sans emprunt et avance l'anneau
    bool ReleaseImage() noexcept {
        if (!mAcquired) {
            return false;
        }
        mNextImage = (mNextImage + 1u) % mImageCount;
        mAcquired = false;
        return true;
    }

    bool IsAcquired() const noexcept {
        return mAcquired;
    }

    std::uint32_t GetLastReleasedIndex() const noexcept {
        return (mNextImage + mImageCount - 1u) % mImageCount;
    }

private:
    std::uint64_t mHandles[kMaxImages]{};
    std::uint32_t mImageCount = 0u;
    std::uint32_t mNextImage = 0u;
    bool mAcquired = false;
};

#endif // CHAINE_D_ECHANGE_H
