#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKMath/NkQuat.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKRenderer/Core/NkRenderGraph.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Materials/NkMaterialCollection.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace nkentseu;
using namespace nkentseu::math;
using namespace nkentseu::renderer;

static void ConfigureAppData(NkAppData &d) { d.appName = "MaSalleLatence"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

const double kPi = 3.14159265358979323846;
constexpr uint32 kMaxSamples = 64u;

double Lacet(double t) {
    const double amplitude = 90.0, duree = 0.400;
    if (t <= 0.0) return 0.0;
    if (t >= duree) return amplitude;
    return amplitude * 0.5 * (1.0 - std::cos(kPi * t / duree));
}

double LacetScene(double tAbs) {
    return Lacet(tAbs - 1.0);
}

NkVec3f VitesseAngulaire(const NkQuatf &from, const NkQuatf &to, float32 dtSeconds) {
    if (dtSeconds <= 0.f) {
        return NkVec3f(0.f, 0.f, 0.f);
    }
    NkQuatf delta = (to * from.Conjugate()).Normalized();
    if (delta.w < 0.f) {
        delta = NkQuatf(-delta.x, -delta.y, -delta.z, -delta.w);
    }
    const float32 angleRad = delta.Angle().Rad();
    if (angleRad <= 1e-6f) {
        return NkVec3f(0.f, 0.f, 0.f);
    }
    return delta.Axis() * (angleRad / dtSeconds);
}

NkQuatf Extrapoler(const NkQuatf &orientation, const NkVec3f &vitesse, float32 dtSeconds) {
    const float32 speedRad = vitesse.Len();
    if (speedRad > 1e-6f) {
        const NkVec3f axis = vitesse * (1.f / speedRad);
        const NkQuatf delta(NkAngle::FromRad(speedRad * dtSeconds), axis);
        return (delta * orientation).Normalized();
    }
    return orientation;
}

float32 EcartDeg(const NkQuatf &a, const NkQuatf &b) {
    return (b * a.Conjugate()).Normalized().Angle().Deg();
}

double ExtraireLacetDeg(const NkQuatf &q) {
    return (2.0 * std::atan2(static_cast<double>(q.y), static_cast<double>(q.w))) * (180.0 / kPi);
}

struct PoseHorodatee {
    NkQuatf pose{};
    NkVec3f vitesse{};
    double time = 0.0;

    NkQuatf PredictAt(double when, bool avecBorne) const noexcept {
        float32 dt = static_cast<float32>(when - time);
        if (avecBorne) {
            dt = NkClamp(dt, -0.1f, 0.1f);
        }
        return Extrapoler(pose, vitesse, dt);
    }
};

class HistoriqueSimulateur {
public:
    void Push(const NkQuatf &q, double t) {
        PoseHorodatee sample;
        sample.pose = q;
        sample.time = t;
        if (mSampleCount > 0u) {
            const PoseHorodatee &prev = mSamples[mSampleHead];
            const float32 dt = static_cast<float32>(t - prev.time);
            if (dt > 1e-6f) {
                sample.vitesse = VitesseAngulaire(prev.pose, q, dt);
            } else {
                sample.vitesse = prev.vitesse;
            }
            mSampleHead = (mSampleHead + 1u) % kMaxSamples;
        } else {
            mSampleHead = 0u;
        }
        mSamples[mSampleHead] = sample;
        if (mSampleCount < kMaxSamples) {
            ++mSampleCount;
        }
    }

    const PoseHorodatee &SampleAt(double now, double latencySeconds) const {
        if (latencySeconds <= 0.0 || mSampleCount <= 1u) {
            return mSamples[mSampleHead];
        }
        const double target = now - latencySeconds;
        uint32 index = mSampleHead;
        for (uint32 i = 0u; i < mSampleCount; ++i) {
            if (mSamples[index].time <= target + 1e-9) {
                return mSamples[index];
            }
            index = (index + kMaxSamples - 1u) % kMaxSamples;
        }
        return mSamples[(mSampleHead + kMaxSamples - (mSampleCount - 1u)) % kMaxSamples];
    }

private:
    PoseHorodatee mSamples[kMaxSamples]{};
    uint32 mSampleHead = 0u;
    uint32 mSampleCount = 0u;
};

void SimulerLatence(int latenceMs) {
    const double periode = 1.0 / 72.0;
    const double latSec = latenceMs * 1e-3;
    const int nbTotal = static_cast<int>(std::round(3.0 * 72.0));

    HistoriqueSimulateur hist;
    double sommeAvec = 0.0, maxAvec = 0.0;
    double sommeSans = 0.0, maxSans = 0.0;
    int compte = 0;

    for (int k = 0; k <= nbTotal; ++k) {
        const double t = k * periode;
        const NkQuatf qVraiMaintenant = NkQuatf::RotateY(
            NkAngle(static_cast<float32>(LacetScene(t)))).Normalized();
        hist.Push(qVraiMaintenant, t);

        if (t >= 1.0 - 1e-9 && t <= 1.9 + 1e-9) {
            const PoseHorodatee &ech = hist.SampleAt(t, latSec);
            const double tAffichage = t + periode;
            const NkQuatf qVraiAffichage = NkQuatf::RotateY(
                NkAngle(static_cast<float32>(LacetScene(tAffichage)))).Normalized();

            const NkQuatf qPredit = ech.PredictAt(tAffichage, true);
            const double errAvec = static_cast<double>(EcartDeg(qPredit, qVraiAffichage));
            const double errSans = static_cast<double>(EcartDeg(ech.pose, qVraiAffichage));

            sommeAvec += errAvec;
            sommeSans += errSans;
            if (errAvec > maxAvec) maxAvec = errAvec;
            if (errSans > maxSans) maxSans = errSans;
            ++compte;
        }
    }

    std::printf("latence %d ms : avec %.4f deg (max %.4f), sans %.4f deg (max %.4f)\n",
                latenceMs, sommeAvec / compte, maxAvec, sommeSans / compte, maxSans);
}

void SimulerBorneUneSeconde(bool avecBorne) {
    const double periode = 1.0 / 72.0;
    const double latSec = 1.0;
    const int nbTotal = static_cast<int>(std::round(3.0 * 72.0));

    HistoriqueSimulateur hist;
    double meilleurEcartCible = 1e9;
    double echRetenuT = 0.0;
    double horizonMs = 0.0;
    double lacetPredit = 0.0;
    double lacetVrai = 0.0;

    for (int k = 0; k <= nbTotal; ++k) {
        const double t = k * periode;
        const NkQuatf qNow = NkQuatf::RotateY(
            NkAngle(static_cast<float32>(LacetScene(t)))).Normalized();
        hist.Push(qNow, t);

        if (t >= 1.5) {
            const PoseHorodatee &ech = hist.SampleAt(t, latSec);
            const double d = std::fabs(ech.time - 1.2);
            if (d < meilleurEcartCible) {
                meilleurEcartCible = d;
                const double tAffichage = t + periode;
                const double dtBrut = tAffichage - ech.time;
                const double dtUtilise = avecBorne
                    ? static_cast<double>(NkClamp(static_cast<float32>(dtBrut), -0.1f, 0.1f))
                    : dtBrut;
                const NkQuatf qPred = ech.PredictAt(tAffichage, avecBorne);
                const NkQuatf qVrai = NkQuatf::RotateY(
                    NkAngle(static_cast<float32>(LacetScene(tAffichage)))).Normalized();

                echRetenuT = ech.time;
                horizonMs = dtUtilise * 1000.0;
                lacetPredit = ExtraireLacetDeg(qPred);
                lacetVrai = ExtraireLacetDeg(qVrai);
            }
        }
    }

    std::printf("%s : echantillon a %.4f s, horizon %.2f ms, predit %.2f deg, vrai %.2f deg\n",
                avecBorne ? "avec borne" : "sans borne",
                echRetenuT, horizonMs, lacetPredit, lacetVrai);
}

const float32 kPiece = 4.00f;
const float32 kPlafond = 2.50f;
const float32 kMur = 0.10f;
const float32 kPorteL = 0.90f;
const float32 kPorteH = 2.00f;
const float32 kFenL = 1.20f;
const float32 kFenH = 1.00f;
const float32 kFenY = 1.40f;
const float32 kTableL = 1.20f;
const float32 kTableP = 0.80f;
const float32 kTableH = 0.75f;
const float32 kDemi = kPiece * 0.5f;
const float32 kYeux = 1.70f;

void Pave(NkRender3D *r3d, NkMeshSystem *meshes, const NkVec3f &centre,
          const NkVec3f &taille, const NkVec3f &teinte, float32 rugosite = 1.f) {
    NkDrawCall3D dc;
    dc.mesh = meshes->GetCube();
    dc.transform = NkMat4f::Translate(centre) * NkMat4f::Scale(taille);
    dc.aabb = { centre - taille * 0.5f, centre + taille * 0.5f };
    dc.tint = teinte;
    dc.metallic = 0.f;
    dc.roughness = rugosite;
    r3d->Submit(dc);
}

void SoumettreLaSalle(NkRender3D *r3d, NkMeshSystem *meshes) {
    const NkVec3f grisMur = { 0.72f, 0.70f, 0.66f };
    const NkVec3f grisSol = { 0.38f, 0.36f, 0.34f };
    const NkVec3f bois = { 0.55f, 0.38f, 0.22f };
    const NkVec3f vitre = { 0.75f, 0.85f, 0.92f };

    NkDrawCall3D sol;
    sol.mesh = meshes->GetPlane();
    sol.transform = NkMat4f::Scale({ kPiece, 1.f, kPiece });
    sol.aabb = { { -kDemi, 0.f, -kDemi }, { kDemi, 0.f, kDemi } };
    sol.castShadow = false;
    sol.tint = grisSol;
    sol.roughness = 1.f;
    r3d->Submit(sol);

    const float32 yMur = kPlafond * 0.5f, bord = kDemi + kMur * 0.5f;
    Pave(r3d, meshes, { 0.f, yMur, -bord }, { kPiece, kPlafond, kMur }, grisMur);
    Pave(r3d, meshes, { 0.f, yMur, bord }, { kPiece, kPlafond, kMur }, grisMur);
    Pave(r3d, meshes, { -bord, yMur, 0.f }, { kMur, kPlafond, kPiece }, grisMur);
    Pave(r3d, meshes, { bord, yMur, 0.f }, { kMur, kPlafond, kPiece }, grisMur);
    Pave(r3d, meshes, { 0.f, kPlafond + kMur * 0.5f, 0.f }, { kPiece, kMur, kPiece }, grisMur);
    Pave(r3d, meshes, { -0.70f, kPorteH * 0.5f, -kDemi + 0.02f }, { kPorteL, kPorteH, 0.04f }, bois, 0.6f);
    Pave(r3d, meshes, { -kDemi + 0.02f, kFenY, -0.90f }, { 0.04f, kFenH, kFenL }, vitre, 0.15f);
    Pave(r3d, meshes, { -kDemi + 0.02f, kFenY, 0.90f }, { 0.04f, kFenH, kFenL }, vitre, 0.15f);

    const float32 tx = 0.60f, tz = 0.70f, ep = 0.05f;
    Pave(r3d, meshes, { tx, kTableH - ep * 0.5f, tz }, { kTableL, ep, kTableP }, bois, 0.5f);
    const float32 pied = 0.06f, hp = kTableH - ep;
    for (int i = 0; i < 4; ++i) {
        const float32 dx = ((i & 1) ? 1.f : -1.f) * (kTableL * 0.5f - pied);
        const float32 dz = ((i & 2) ? 1.f : -1.f) * (kTableP * 0.5f - pied);
        Pave(r3d, meshes, { tx + dx, hp * 0.5f, tz + dz }, { pied, hp, pied }, bois, 0.6f);
    }
    Pave(r3d, meshes, { -1.10f, 0.50f, 1.20f }, { 1.f, 1.f, 1.f }, { 0.85f, 0.80f, 0.30f }, 0.8f);
}

} // namespace

int nkmain(const NkEntryState &state) {
    (void)state;

    const int latences[5] = { 0, 10, 20, 40, 80 };
    for (int i = 0; i < 5; ++i) {
        SimulerLatence(latences[i]);
    }
    SimulerBorneUneSeconde(false);
    SimulerBorneUneSeconde(true);
    std::fflush(stdout);

    if (std::getenv("MASALLE_SANS_FENETRE") != nullptr) {
        return 0;
    }

    NkWindowConfig cfg;
    cfg.title = "Ma salle - Latence";
    cfg.width = 1280;
    cfg.height = 720;
    cfg.centered = true;
    NkWindow fenetre(cfg);
    if (!fenetre.IsValid()) return 1;

    NkDeviceInitInfo devInit{};
    devInit.surface = fenetre.GetSurfaceDesc();
    devInit.width = fenetre.GetSize().x;
    devInit.height = fenetre.GetSize().y;
    NkIDevice *device = NkDeviceFactory::CreateAutoDetect(devInit);
    if (!device) return 1;

    NkRendererConfig cfgSalle = NkRendererConfig::ForGame(device->GetApi(), devInit.width, devInit.height);
    cfgSalle.Disable(NK_SS_VFX);
    NkRenderer *renderer = NkRenderer::Create(device, cfgSalle);
    if (!renderer || !renderer->Initialize()) {
        NkDeviceFactory::Destroy(device);
        return 1;
    }

    const uint64 maxImg = std::getenv("MASALLE_EXIT") ? std::strtoull(std::getenv("MASALLE_EXIT"), nullptr, 10) : 0;
    uint64 img = 0;
    while (fenetre.IsOpen()) {
        NkEvent *ev = nullptr;
        while (NkEvents().PollEvent(ev)) {
            if (ev->As<NkWindowCloseEvent>()) fenetre.Close();
        }
        if (!fenetre.IsOpen()) break;
        if (renderer->BeginFrame()) {
            NkRender3D *r3d = renderer->GetRender3D();
            NkCamera3DData cd;
            cd.position = { 0.30f, kYeux, 1.20f };
            cd.target = { -0.70f, 1.10f, -kDemi };
            cd.up = { 0.f, 1.f, 0.f };
            cd.fovY = 70.f;
            cd.aspect = static_cast<float32>(devInit.width) / static_cast<float32>(devInit.height);
            cd.nearPlane = 0.05f;
            cd.farPlane = 100.f;

            NkSceneContext sctx;
            sctx.camera = NkCamera3D(cd);
            sctx.time = static_cast<float32>(img) / 60.f;
            r3d->SetIBLStrength(0.35f);

            NkLightDesc soleil;
            soleil.type = NkLightType::NK_DIRECTIONAL;
            soleil.direction = { -0.5f, -1.f, -0.35f };
            soleil.color = { 1.f, 0.96f, 0.88f };
            soleil.intensity = 3.f;
            soleil.castShadow = false;
            sctx.lights.PushBack(soleil);

            r3d->BeginScene(sctx);
            SoumettreLaSalle(r3d, renderer->GetMeshSystem());
            renderer->Present();
            renderer->EndFrame();
        }
        if (maxImg > 0 && ++img >= maxImg) break;
    }

    NkRenderer::Destroy(renderer);
    NkDeviceFactory::Destroy(device);
    return 0;
}
