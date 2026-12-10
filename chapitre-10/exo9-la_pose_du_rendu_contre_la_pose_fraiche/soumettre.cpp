#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKEvent/NkMouseEvent.h"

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

#include "NKXR/NKXR.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace nkentseu;
using namespace nkentseu::math;
using namespace nkentseu::renderer;
using namespace nkentseu::xr;

static void ConfigureAppData(NkAppData &d) { d.appName = "MaSalleReprojection"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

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

void Pave(NkRender3D *r3d, NkMeshSystem *meshes, const NkVec3f &centre,
          const NkVec3f &taille, const NkVec3f &teinte, float32 rugosite = 0.7f) {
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
    const NkVec3f orange = { 0.94f, 0.40f, 0.12f };
    const NkVec3f bleuPilier = { 0.16f, 0.48f, 0.84f };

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

    const float32 tx = -0.38f, tz = -1.15f, ep = 0.05f;
    Pave(r3d, meshes, { tx, kTableH - ep * 0.5f, tz }, { kTableL, ep, kTableP }, bois, 0.5f);
    const float32 pied = 0.06f, hp = kTableH - ep;
    for (int i = 0; i < 4; ++i) {
        const float32 dx = ((i & 1) ? 1.f : -1.f) * (kTableL * 0.5f - pied);
        const float32 dz = ((i & 2) ? 1.f : -1.f) * (kTableP * 0.5f - pied);
        Pave(r3d, meshes, { tx + dx, hp * 0.5f, tz + dz }, { pied, hp, pied }, bois, 0.6f);
    }

    // Pilier repere vertical bleu et cube orange poses sur la table (x = -0.38, z = -1.15)
    Pave(r3d, meshes, { tx, kTableH + 0.35f, tz }, { 0.07f, 0.70f, 0.07f }, bleuPilier, 0.35f);
    Pave(r3d, meshes, { tx, kTableH + 0.11f, tz + 0.18f }, { 0.20f, 0.20f, 0.20f }, orange, 0.35f);
}

// Extrait l'angle de lacet (yaw en radians autour de +Y) d'une orientation XR.
float32 ExtraireLacetRad(const NkQuatf &q) {
    const NkVec3f avant = q * NkVec3f(0.f, 0.f, -1.f);
    return std::atan2(-avant.x, -avant.z);
}

uint64 EnvU64(const char *nom, uint64 defaut) {
    const char *t = std::getenv(nom);
    if (!t || !*t) return defaut;
    return static_cast<uint64>(std::strtoull(t, nullptr, 10));
}

} // namespace

int nkmain(const NkEntryState &state) {
    (void)state;

    NkWindowConfig cfg;
    cfg.title = "Ma salle - Pose du rendu vs pose fraiche";
    cfg.width = 1280;
    cfg.height = 720;
    cfg.centered = true;
    cfg.vsync = false;

    NkWindow fenetre(cfg);
    if (!fenetre.IsValid()) return 1;

    NkDeviceInitInfo devInit{};
    devInit.surface = fenetre.GetSurfaceDesc();
    devInit.width = fenetre.GetSize().x;
    devInit.height = fenetre.GetSize().y;
    devInit.api = NkGraphicsApi::NK_GFX_API_VULKAN;

    NkIDevice *device = NkDeviceFactory::CreateForApi(NkGraphicsApi::NK_GFX_API_VULKAN, devInit);
    if (!device || !device->IsValid()) {
        device = NkDeviceFactory::CreateAutoDetect(devInit);
    }
    if (!device || !device->IsValid()) return 1;

    NkXrSessionDesc xrDesc{};
    xrDesc.backend = NkXrBackendType::NK_XR_BACKEND_SIMULATOR;
    xrDesc.window = &fenetre;
    xrDesc.simulator.eyeHeightMeters = 1.45f;
    xrDesc.simulator.displayHz = 72.0f;

    NkXrSession *session = NkXrSession::Create(xrDesc);
    if (!session) return 1;

    const NkXrSystemInfo sysInfo = session->GetSystemInfo();
    const uint32 wOeil = sysInfo.views[0].recommendedWidth;
    const uint32 hOeil = sysInfo.views[0].recommendedHeight;

    NkXrSwapchain *chaines[NK_XR_EYE_COUNT]{};
    for (uint32 e = 0; e < NK_XR_EYE_COUNT; ++e) {
        NkXrSwapchainDesc sd{};
        sd.width = wOeil;
        sd.height = hOeil;
        sd.imageCount = 3;
        sd.eye = static_cast<NkXrEye>(e);
        sd.name = (e == 0) ? "SwapGauche" : "SwapDroite";
        chaines[e] = session->CreateSwapchain(sd);
    }

    NkRendererConfig cfgEcran = NkRendererConfig::For2D(device->GetApi(), devInit.width, devInit.height);
    cfgEcran.Enable(NK_SS_OFFSCREEN);
    NkRenderer *rEcran = NkRenderer::Create(device, cfgEcran);
    if (!rEcran || !rEcran->Initialize()) return 1;
    rEcran->SetFrameRateCap(72.0f);

    NkOffscreenTarget *cibleOeil[NK_XR_EYE_COUNT]{};
    NkRenderer *rendererOeil[NK_XR_EYE_COUNT]{};
    for (uint32 e = 0; e < NK_XR_EYE_COUNT; ++e) {
        NkOffscreenDesc od;
        od.width = wOeil;
        od.height = hOeil;
        od.hasDepth = true;
        od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
        od.readable = true;
        od.readback = false;
        od.name = (e == 0) ? "TexGauche" : "TexDroite";
        cibleOeil[e] = rEcran->CreateOffscreen(od);

        NkRendererConfig cfgSalle = NkRendererConfig::ForGame(device->GetApi(), wOeil, hOeil);
        cfgSalle.Disable(NK_SS_RENDER2D);
        cfgSalle.Disable(NK_SS_TEXT);
        cfgSalle.Disable(NK_SS_OVERLAY);
        cfgSalle.Disable(NK_SS_VFX);
        cfgSalle.Enable(NK_SS_OFFSCREEN);
        rendererOeil[e] = NkRenderer::Create(device, cfgSalle);
        rendererOeil[e]->Initialize();
        NkPostConfig pp = rendererOeil[e]->GetConfig().postProcess;
        pp.ssao = false;
        rendererOeil[e]->SetPostConfig(pp);
        rendererOeil[e]->SetRenderSizeOverride(wOeil, hOeil);
        rendererOeil[e]->SetFinalColorTarget(rEcran->GetTextures()->GetRHIHandle(cibleOeil[e]->GetColorResult()));
    }

    // Cible de recomposition simulant le timewarp du casque pour la capture comparative
    NkOffscreenDesc odComp;
    odComp.width = devInit.width;
    odComp.height = devInit.height;
    odComp.hasDepth = true;
    odComp.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
    odComp.readable = true;
    odComp.readback = true;
    odComp.name = "SortieCompositeur";
    NkOffscreenTarget *cibleComp = rEcran->CreateOffscreen(odComp);
    rEcran->SetFinalColorTargetMirror(rEcran->GetTextures()->GetRHIHandle(cibleComp->GetColorResult()), true);

    NkXrEvent xrEv{};
    while (session->PollEvent(xrEv)) {
    }
    session->Begin();

    const uint64 trameCapture = EnvU64("MASALLE_SHOT", 16);
    const uint64 trameSortie = EnvU64("MASALLE_EXIT", 18);
    uint64 trame = 0;
    bool tourne = true;

    while (tourne && fenetre.IsOpen()) {
        // Mouvement rapide de rotation de la tete vers la gauche autour de l'instant capture
        if (trame >= 10) {
            NkEvents().PostEvent(NkMouseRawEvent(-24, 0, 0, fenetre.GetId()), fenetre.GetId());
        }

        NkEvent *ev = nullptr;
        while (NkEvents().PollEvent(ev)) {
            if (ev->As<NkWindowCloseEvent>() != nullptr) tourne = false;
        }
        if (!tourne) break;
        while (session->PollEvent(xrEv)) {
        }

        NkXrFrameState fs{};
        if (!session->WaitFrame(fs)) break;
        session->BeginFrame();

        // 1. Pose au moment ou l'on calcule les matrices et dessine l'image :
        const NkXrTime instantCalcul = NkXrSession::Now();
        NkXrView vuesRendu[NK_XR_EYE_COUNT]{};
        session->LocateViews(NkXrSpace(NkXrSpaceType::NK_XR_SPACE_STAGE), instantCalcul, vuesRendu);

        uint32 indexAcquis[NK_XR_EYE_COUNT]{};
        for (uint32 e = 0; e < NK_XR_EYE_COUNT; ++e) {
            chaines[e]->AcquireImage(indexAcquis[e]);
        }

        // La tete continue de tourner PENDANT que le GPU dessine la scene :
        // a l'instant d'affichage reel (predictedDisplayTime + latence de rendu),
        // la tete a deja tourne plus loin que vuesRendu.
        const NkXrTime instantAffichageReel = fs.predictedDisplayTime + 28000000LL;

        // ---------------------------------------------------------------------
        // VERSION JUSTE (ACTIVE -> rendu.png) :
        // La couche soumise porte EXACTEMENT les poses vuesRendu employees pour
        // dessiner les textures. Le compositeur connait l'ecart (reel - soumis)
        // et reprojette l'image exactement en place !
        // ---------------------------------------------------------------------
        NkXrLayerProjection couche{};
        couche.space = NkXrSpaceType::NK_XR_SPACE_STAGE;
        for (uint32 e = 0; e < NK_XR_EYE_COUNT; ++e) {
            couche.views[e].pose.position = vuesRendu[e].position;
            couche.views[e].pose.orientation = vuesRendu[e].orientation;
            couche.views[e].fov = vuesRendu[e].fov;
            couche.views[e].swapchain = chaines[e];
            couche.views[e].imageIndex = indexAcquis[e];
        }

        // ---------------------------------------------------------------------
        // VERSION FAUTIVE (EN COMMENTAIRE — a servi a capturer fraiche.png) :
        // On redemande une pose "fraiche" juste avant EndFrame ! Le compositeur
        // croit alors que l'image a deja ete dessinee depuis cette nouvelle pose
        // (reel - soumis == 0) : il ne corrige RIEN et la scene glisse !
        //
        // NkXrView vuesFraiches[NK_XR_EYE_COUNT]{};
        // session->LocateViews(NkXrSpace(NkXrSpaceType::NK_XR_SPACE_STAGE),
        //                      instantAffichageReel, vuesFraiches);
        // NkXrLayerProjection couche{};
        // couche.space = NkXrSpaceType::NK_XR_SPACE_STAGE;
        // for (uint32 e = 0; e < NK_XR_EYE_COUNT; ++e) {
        //     couche.views[e].pose.position = vuesFraiches[e].position;
        //     couche.views[e].pose.orientation = vuesFraiches[e].orientation;
        //     couche.views[e].fov = vuesFraiches[e].fov;
        //     couche.views[e].swapchain = chaines[e];
        //     couche.views[e].imageIndex = indexAcquis[e];
        // }
        // ---------------------------------------------------------------------

        NkXrView vuesReellesAffichage[NK_XR_EYE_COUNT]{};
        session->LocateViews(NkXrSpace(NkXrSpaceType::NK_XR_SPACE_STAGE),
                             instantAffichageReel, vuesReellesAffichage);

        if (rEcran->BeginFrame()) {
            NkICommandBuffer *cmd = rEcran->GetCmd();

            // Dessin des deux yeux avec vuesRendu (ce que la carte a reellement dessine)
            for (uint32 e = 0; e < NK_XR_EYE_COUNT; ++e) {
                NkRenderer *ren = rendererOeil[e];
                NkRender3D *r3d = ren->GetRender3D();
                ren->FlushGraphRebuilds();
                r3d->ResetFrame();
                if (auto *mc = ren->GetMaterialCollection()) mc->Upload();

                const NkVec3f posOeil = vuesRendu[e].position;
                const NkVec3f avant = vuesRendu[e].orientation * NkVec3f(0.f, 0.f, -1.f);
                const NkVec3f haut = vuesRendu[e].orientation * NkVec3f(0.f, 1.f, 0.f);

                NkCamera3DData cd;
                cd.position = posOeil;
                cd.target = posOeil + avant;
                cd.up = haut;
                cd.fovY = (std::fabs(vuesRendu[e].fov.angleUp) + std::fabs(vuesRendu[e].fov.angleDown)) * (180.f / 3.14159265f);
                cd.aspect = static_cast<float32>(wOeil) / static_cast<float32>(hOeil);
                cd.nearPlane = 0.05f;
                cd.farPlane = 100.f;

                NkSceneContext sctx;
                sctx.camera = NkCamera3D(cd);
                sctx.time = static_cast<float32>(trame) / 72.f;
                r3d->SetIBLStrength(0.45f);

                NkLightDesc soleil;
                soleil.type = NkLightType::NK_DIRECTIONAL;
                soleil.direction = { -0.45f, -1.0f, -0.40f };
                soleil.color = { 1.f, 0.97f, 0.90f };
                soleil.intensity = 3.0f;
                soleil.castShadow = false;
                sctx.lights.PushBack(soleil);

                r3d->BeginScene(sctx);
                SoumettreLaSalle(r3d, ren->GetMeshSystem());
                if (auto *graph = ren->GetRenderGraph()) graph->Execute(cmd);
            }

            // Reprojection par le compositeur : decalage angulaire = lacetReel - lacetSoumis.
            // Un repere vert fixe dans le monde indique la position reelle exacte du pilier bleu
            // a l'instant d'affichage reel : en version juste le pilier bleu tombe pile dessus,
            // en version fraiche il glisse a cote !
            const float32 demiL = static_cast<float32>(devInit.width) * 0.5f;
            const float32 hautF = static_cast<float32>(devInit.height);

            if (auto *r2dEcran = rEcran->GetRender2D()) {
                r2dEcran->Begin(cmd, devInit.width, devInit.height);
                r2dEcran->FillRect({ 0.f, 0.f, static_cast<float32>(devInit.width), hautF },
                                   { 0.07f, 0.08f, 0.10f, 1.0f });
                for (uint32 e = 0; e < NK_XR_EYE_COUNT; ++e) {
                    const float32 xBase = (e == 0) ? 0.f : demiL;
                    if (e == 1) {
                        // Masque le debordement droit eventuel de l'oeil gauche reprojete
                        r2dEcran->FillRect({ demiL, 0.f, demiL, hautF }, { 0.07f, 0.08f, 0.10f, 1.0f });
                    }

                    const float32 fovH = std::fabs(couche.views[e].fov.angleLeft)
                                       + std::fabs(couche.views[e].fov.angleRight);
                    const float32 demiFovH = fovH * 0.5f;
                    const float32 lacetSoumis = ExtraireLacetRad(couche.views[e].pose.orientation);
                    const float32 lacetReel   = ExtraireLacetRad(vuesReellesAffichage[e].orientation);

                    // Reprojection du compositeur : decalage = lacetReel - lacetSoumis
                    const float32 correctionRad = lacetReel - lacetSoumis;
                    const float32 decalPx = ( std::tan(correctionRad) / std::tan(demiFovH) ) * (demiL * 0.5f);

                    r2dEcran->DrawImage(cibleOeil[e]->GetColorResult(),
                                        { xBase + decalPx, 0.f, demiL, hautF });

                    // Mire verte fixe dans le monde sur l'axe exact du pilier bleu (x = -0.38, z = -1.15)
                    const float32 dxMonde = -0.38f - vuesReellesAffichage[e].position.x;
                    const float32 dzMonde = -1.15f - vuesReellesAffichage[e].position.z;
                    const float32 anglePilierMonde = std::atan2(-dxMonde, -dzMonde);
                    const float32 angleRelReel = lacetReel - anglePilierMonde;
                    const float32 xPilierMondePx = xBase + demiL * 0.5f
                                                 + (std::tan(angleRelReel) / std::tan(demiFovH)) * (demiL * 0.5f);
                    r2dEcran->FillRect({ xPilierMondePx - 2.f, 36.f, 4.f, hautF - 72.f },
                                       { 0.16f, 0.92f, 0.37f, 0.92f });
                }
                // Separateur central stereo
                r2dEcran->FillRect({ demiL - 2.f, 0.f, 4.f, hautF }, { 0.04f, 0.04f, 0.06f, 1.0f });
                r2dEcran->End();
            }

            rEcran->Present();
            rEcran->EndFrame();
        }

        for (uint32 e = 0; e < NK_XR_EYE_COUNT; ++e) {
            chaines[e]->ReleaseImage();
        }

        NkXrFrameEndInfo endInfo{};
        endInfo.displayTime = fs.predictedDisplayTime;
        endInfo.projection = &couche;
        session->EndFrame(endInfo);

        ++trame;
        if (trameCapture != 0 && trame == trameCapture) {
            const char *chemin = std::getenv("MASALLE_SHOT_PATH");
            if (!chemin || !*chemin) chemin = "rendu.png";
            cibleComp->Capture(chemin);
        }
        if (trameSortie != 0 && trame >= trameSortie) {
            tourne = false;
        }
    }

    session->RequestExit();
    while (session->PollEvent(xrEv)) {
    }
    session->End();
    for (uint32 e = 0; e < NK_XR_EYE_COUNT; ++e) {
        session->DestroySwapchain(chaines[e]);
        NkRenderer::Destroy(rendererOeil[e]);
    }
    NkXrSession::Destroy(session);
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    fenetre.Close();
    return 0;
}
