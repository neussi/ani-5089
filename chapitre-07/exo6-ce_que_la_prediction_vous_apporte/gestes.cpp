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

static void ConfigureAppData(NkAppData &d) { d.appName = "MaSalleGestes"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

const double kPi = 3.14159265358979323846;

double LacetGeste(double t, double amplitude, double duree) {
    if (t <= 0.0) return 0.0;
    if (t >= duree) return amplitude;
    return amplitude * 0.5 * (1.0 - std::cos(kPi * t / duree));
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

void EvaluerGeste(const char *etiquette, double amplitudeDeg, double dureeSec) {
    const double periode = 1.0 / 72.0;
    const float32 dt = static_cast<float32>(periode);
    const int nbPas = static_cast<int>( std::ceil(dureeSec / periode) );

    NkQuatf posePrec = NkQuatf::RotateY(NkAngle(0.f));
    double sommeAvec = 0.0;
    double sommeSans = 0.0;
    int compte = 0;

    for (int k = 1; k <= nbPas; ++k) {
        const double t = k * periode;
        const NkQuatf poseCourante = NkQuatf::RotateY(
            NkAngle(static_cast<float32>(LacetGeste(t, amplitudeDeg, dureeSec)))).Normalized();
        const NkVec3f vit = VitesseAngulaire(posePrec, poseCourante, dt);

        const NkQuatf posePredite = Extrapoler(poseCourante, vit, dt);
        const NkQuatf poseVraieAffichage = NkQuatf::RotateY(
            NkAngle(static_cast<float32>(LacetGeste(t + periode, amplitudeDeg, dureeSec)))).Normalized();

        sommeAvec += static_cast<double>(EcartDeg(posePredite, poseVraieAffichage));
        sommeSans += static_cast<double>(EcartDeg(poseCourante, poseVraieAffichage));
        ++compte;

        posePrec = poseCourante;
    }

    const double moyAvec = sommeAvec / compte;
    const double moySans = sommeSans / compte;
    const double rapport = (moyAvec > 1e-9) ? (moySans / moyAvec) : 0.0;

    std::printf("%s : avec %.4f deg, sans %.4f deg, rapport %.2f\n",
                etiquette, moyAvec, moySans, rapport);
}

const float32 kPiece = 4.00f;
const float32 kPlafond = 2.50f;
const float32 kMur = 0.10f;
const float32 kDemi = kPiece * 0.5f;
const float32 kYeux = 1.70f;

void Pave(NkRender3D *r3d, NkMeshSystem *meshes, const NkVec3f &centre,
          const NkVec3f &taille, const NkVec3f &teinte) {
    NkDrawCall3D dc;
    dc.mesh = meshes->GetCube();
    dc.transform = NkMat4f::Translate(centre) * NkMat4f::Scale(taille);
    dc.aabb = { centre - taille * 0.5f, centre + taille * 0.5f };
    dc.tint = teinte;
    r3d->Submit(dc);
}

void SoumettreLaSalle(NkRender3D *r3d, NkMeshSystem *meshes) {
    NkDrawCall3D sol;
    sol.mesh = meshes->GetPlane();
    sol.transform = NkMat4f::Scale({ kPiece, 1.f, kPiece });
    sol.aabb = { { -kDemi, 0.f, -kDemi }, { kDemi, 0.f, kDemi } };
    sol.castShadow = false;
    sol.tint = { 0.38f, 0.36f, 0.34f };
    r3d->Submit(sol);
    const float32 yMur = kPlafond * 0.5f, bord = kDemi + kMur * 0.5f;
    const NkVec3f gris = { 0.72f, 0.70f, 0.66f };
    Pave(r3d, meshes, { 0.f, yMur, -bord }, { kPiece, kPlafond, kMur }, gris);
    Pave(r3d, meshes, { 0.f, yMur, bord }, { kPiece, kPlafond, kMur }, gris);
    Pave(r3d, meshes, { -bord, yMur, 0.f }, { kMur, kPlafond, kPiece }, gris);
    Pave(r3d, meshes, { bord, yMur, 0.f }, { kMur, kPlafond, kPiece }, gris);
}

} // namespace

int nkmain(const NkEntryState &state) {
    (void)state;

    // Calcul au demarrage, avant d'ouvrir la fenetre :
    EvaluerGeste("lent (30 deg en 800 ms)", 30.0, 0.800);
    EvaluerGeste("rapide (90 deg en 400 ms)", 90.0, 0.400);
    EvaluerGeste("demi-tour (180 deg en 250 ms)", 180.0, 0.250);
    std::fflush(stdout);

    if (std::getenv("MASALLE_SANS_FENETRE") != nullptr) {
        return 0;
    }

    NkWindowConfig cfg;
    cfg.title = "Ma salle - Exo6";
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
            NkCamera3DData cd;
            cd.position = { 0.3f, kYeux, 1.2f };
            cd.target = { -0.7f, 1.1f, -kDemi };
            cd.up = { 0.f, 1.f, 0.f };
            NkSceneContext sctx;
            sctx.camera = NkCamera3D(cd);
            renderer->GetRender3D()->BeginScene(sctx);
            SoumettreLaSalle(renderer->GetRender3D(), renderer->GetMeshSystem());
            renderer->Present();
            renderer->EndFrame();
        }
        if (maxImg > 0 && ++img >= maxImg) break;
    }

    NkRenderer::Destroy(renderer);
    NkDeviceFactory::Destroy(device);
    return 0;
}
