#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"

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
using namespace nkentseu::renderer;

static void ConfigureAppData(NkAppData &d) { d.appName = "MaSalleModeles"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

const double kPi = 3.14159265358979323846;

double LacetDoux(double t, double amplitude, double duree) {
    if (t <= 0.0) return 0.0;
    if (t >= duree) return amplitude;
    return amplitude * 0.5 * (1.0 - std::cos(kPi * t / duree));
}

// Dans l'arret brusque, la tete tourne deja a vitesse constante, puis s'arrete net a t = duree.
double LacetArretBrusque(double t, double vitesseDegParSec, double duree) {
    if (t >= duree) return vitesseDegParSec * duree;
    return vitesseDegParSec * t;
}

template <typename Fn>
void EvaluerDeuxModeles(const char *etiquette, double dureeGeste, Fn signalLacet) {
    const double periode = 1.0 / 72.0;
    const double finMesure = dureeGeste + 0.200; // geste + 200 ms qui suivent

    double y_km2 = signalLacet(-2.0 * periode);
    double y_km1 = signalLacet(-1.0 * periode);

    double sommeVit = 0.0, maxVit = 0.0;
    double sommeAcc = 0.0, maxAcc = 0.0;
    int compte = 0;

    for (int k = 0; ; ++k) {
        const double t = k * periode;
        if (t > finMesure + 1e-9) {
            break;
        }
        const double y_k = signalLacet(t);
        const double y_vrai = signalLacet(t + periode);

        // Modele a vitesse constante (2 poses : y_k et y_km1)
        const double vitesse = (y_k - y_km1) / periode;
        const double predVitesse = y_k + vitesse * periode;

        // Modele a acceleration constante (3 poses : y_k, y_km1 et y_km2)
        const double vitessePrec = (y_km1 - y_km2) / periode;
        const double acceleration = (vitesse - vitessePrec) / periode;
        const double predAccel = y_k + vitesse * periode + 0.5 * acceleration * periode * periode;

        const double errV = std::fabs(predVitesse - y_vrai);
        const double errA = std::fabs(predAccel - y_vrai);

        sommeVit += errV;
        sommeAcc += errA;
        if (errV > maxVit) maxVit = errV;
        if (errA > maxAcc) maxAcc = errA;
        ++compte;

        y_km2 = y_km1;
        y_km1 = y_k;
    }

    std::printf("%s : vitesse %.4f deg (max %.4f), acceleration %.4f deg (max %.4f)\n",
                etiquette, sommeVit / compte, maxVit, sommeAcc / compte, maxAcc);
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

    // Calcul au demarrage de la salle, avant d'ouvrir la fenetre :
    EvaluerDeuxModeles("lent (30 deg en 800 ms)", 0.800,
                       [](double t) { return LacetDoux(t, 30.0, 0.800); });
    EvaluerDeuxModeles("rapide (90 deg en 400 ms)", 0.400,
                       [](double t) { return LacetDoux(t, 90.0, 0.400); });
    EvaluerDeuxModeles("demi-tour (180 deg en 250 ms)", 0.250,
                       [](double t) { return LacetDoux(t, 180.0, 0.250); });
    EvaluerDeuxModeles("arret (120 deg/s sur 400 ms puis arret net)", 0.400,
                       [](double t) { return LacetArretBrusque(t, 120.0, 0.400); });
    std::fflush(stdout);

    if (std::getenv("MASALLE_SANS_FENETRE") != nullptr) {
        return 0;
    }

    NkWindowConfig cfg;
    cfg.title = "Ma salle - Modeles";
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
