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

#include "NKXR/NKXR.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace nkentseu;
using namespace nkentseu::math;
using namespace nkentseu::renderer;
using namespace nkentseu::xr;

static void ConfigureAppData(NkAppData &d) { d.appName = "MaSalleBoucleReprise"; }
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
const float32 kTableL = 1.40f;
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

void SoumettreLaSalle(NkRender3D *r3d, NkMeshSystem *meshes, uint32 tramesRendues) {
    const NkVec3f grisMur = { 0.72f, 0.70f, 0.66f };
    const NkVec3f grisSol = { 0.38f, 0.36f, 0.34f };
    const NkVec3f bois = { 0.55f, 0.38f, 0.22f };
    const NkVec3f vitre = { 0.75f, 0.85f, 0.92f };
    const NkVec3f orange = { 0.95f, 0.42f, 0.12f };
    const NkVec3f bleuRepere = { 0.18f, 0.52f, 0.88f };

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

    const float32 tx = 0.0f, tz = -0.70f, ep = 0.05f;
    Pave(r3d, meshes, { tx, kTableH - ep * 0.5f, tz }, { kTableL, ep, kTableP }, bois, 0.5f);
    const float32 pied = 0.06f, hp = kTableH - ep;
    for (int i = 0; i < 4; ++i) {
        const float32 dx = ((i & 1) ? 1.f : -1.f) * (kTableL * 0.5f - pied);
        const float32 dz = ((i & 2) ? 1.f : -1.f) * (kTableP * 0.5f - pied);
        Pave(r3d, meshes, { tx + dx, hp * 0.5f, tz + dz }, { pied, hp, pied }, bois, 0.6f);
    }

    // Repere bleu a gauche (ou la boucle fautive reste figee a la trame 5) et a droite (reprise trame 20)
    Pave(r3d, meshes, { -0.35f, kTableH + 0.01f, tz - 0.18f }, { 0.05f, 0.02f, 0.18f }, bleuRepere, 0.4f);
    Pave(r3d, meshes, {  0.40f, kTableH + 0.01f, tz - 0.18f }, { 0.05f, 0.02f, 0.18f }, bleuRepere, 0.4f);

    // Le cube orange avance de 7,5 cm a chaque trame effectivement rendue (-0.60 m -> +0.45 m sur 15 trames rendues)
    const float32 xCube = -0.65f + static_cast<float32>(tramesRendues) * 0.07f;
    Pave(r3d, meshes, { xCube, kTableH + 0.085f, tz }, { 0.17f, 0.17f, 0.17f }, orange, 0.35f);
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
    cfg.title = "Ma salle - La boucle qui ne reprend jamais";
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
    xrDesc.simulator.poseFixed = true;
    xrDesc.simulator.position = { 0.0f, 1.55f, 0.52f };
    xrDesc.simulator.yawDegrees = 0.0f;
    xrDesc.simulator.pitchDegrees = -24.0f;
    xrDesc.simulator.displayHz = 60.0f;

    NkXrSession *session = NkXrSession::Create(xrDesc);
    if (!session) return 1;

    NkXrActionSet jeuActions;
    jeuActions.CreateAction({
        "saisir",
        NkXrActionType::NK_XR_ACTION_BOOL,
        NkXrActionUsage::NK_XR_USAGE_GRAB
    });
    session->AttachActionSet(jeuActions);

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

    NkOffscreenTarget *cibleOeil[NK_XR_EYE_COUNT]{};
    NkRenderer *rendererOeil[NK_XR_EYE_COUNT]{};
    for (uint32 e = 0; e < NK_XR_EYE_COUNT; ++e) {
        NkOffscreenDesc od;
        od.width = wOeil;
        od.height = hOeil;
        od.hasDepth = true;
        od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
        od.readable = true;
        od.readback = (e == 0);
        od.name = (e == 0) ? "BoucleGauche" : "BoucleDroite";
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

    NkXrEvent xrEv{};
    while (session->PollEvent(xrEv)) {
    }
    session->Begin();

    const char *cheminJournal = std::getenv("MASALLE_JOURNAL_PATH");
    std::FILE *fJournal = (cheminJournal && *cheminJournal) ? std::fopen(cheminJournal, "w") : nullptr;

    const uint64 trameCapture = EnvU64("MASALLE_SHOT", 20);
    const uint64 totalTrames = EnvU64("MASALLE_EXIT", 20);
    uint32 tramesRendues = 0;

    for (uint64 trame = 1; trame <= totalTrames && fenetre.IsOpen(); ++trame) {
        // 1. Pompe d'evenements fenetre + XR
        NkEvent *ev = nullptr;
        while (NkEvents().PollEvent(ev)) {
        }
        while (session->PollEvent(xrEv)) {
        }

        int rend = 0;
        int debut = 0;
        int fin = 0;

        // 2. Attente de trame
        NkXrFrameState fs{};
        if (session->WaitFrame(fs)) {
            // Simulation d'une pause de cinq trames (casque pose aux trames 6 a 10) :
            // on force shouldRender a faux pendant cinq trames, puis on le remet a vrai.
            if (trame >= 6 && trame <= 10) {
                fs.shouldRender = false;
            }

            // 3. Debut de trame
            if (session->BeginFrame()) {
                debut = 1;

                // 4. Synchronisation des actions
                session->SyncActions();

                NkXrLayerProjection couche{};
                couche.space = NkXrSpaceType::NK_XR_SPACE_STAGE;

                NkXrFrameEndInfo endInfo{};
                endInfo.displayTime = fs.predictedDisplayTime;
                endInfo.projection = nullptr;

                // 5. Rendu conditionnel
                if (fs.shouldRender) {
                    rend = 1;
                    ++tramesRendues;

                    NkXrView vues[NK_XR_EYE_COUNT]{};
                    session->LocateViews(NkXrSpace(NkXrSpaceType::NK_XR_SPACE_STAGE),
                                         fs.predictedDisplayTime, vues);

                    uint32 idxImg[NK_XR_EYE_COUNT]{};
                    for (uint32 e = 0; e < NK_XR_EYE_COUNT; ++e) {
                        chaines[e]->AcquireImage(idxImg[e]);
                    }

                    if (rEcran->BeginFrame()) {
                        NkICommandBuffer *cmd = rEcran->GetCmd();
                        for (uint32 e = 0; e < NK_XR_EYE_COUNT; ++e) {
                            NkRenderer *ren = rendererOeil[e];
                            NkRender3D *r3d = ren->GetRender3D();
                            ren->FlushGraphRebuilds();
                            r3d->ResetFrame();
                            if (auto *mc = ren->GetMaterialCollection()) mc->Upload();

                            const NkVec3f posOeil = vues[e].position;
                            const NkVec3f avant = vues[e].orientation * NkVec3f(0.f, 0.f, -1.f);
                            const NkVec3f haut = vues[e].orientation * NkVec3f(0.f, 1.f, 0.f);

                            NkCamera3DData cd;
                            cd.position = posOeil;
                            cd.target = posOeil + avant;
                            cd.up = haut;
                            cd.fovY = (std::fabs(vues[e].fov.angleUp) + std::fabs(vues[e].fov.angleDown)) * (180.f / 3.14159265f);
                            cd.aspect = static_cast<float32>(wOeil) / static_cast<float32>(hOeil);
                            cd.nearPlane = 0.05f;
                            cd.farPlane = 100.f;

                            NkSceneContext sctx;
                            sctx.camera = NkCamera3D(cd);
                            sctx.time = static_cast<float32>(trame) / 60.f;
                            r3d->SetIBLStrength(0.45f);

                            NkLightDesc soleil;
                            soleil.type = NkLightType::NK_DIRECTIONAL;
                            soleil.direction = { -0.45f, -1.0f, -0.40f };
                            soleil.color = { 1.f, 0.97f, 0.90f };
                            soleil.intensity = 3.0f;
                            soleil.castShadow = false;
                            sctx.lights.PushBack(soleil);

                            r3d->BeginScene(sctx);
                            SoumettreLaSalle(r3d, ren->GetMeshSystem(), tramesRendues);
                            if (auto *graph = ren->GetRenderGraph()) graph->Execute(cmd);
                        }

                        const float32 demiL = static_cast<float32>(devInit.width) * 0.5f;
                        const float32 hautF = static_cast<float32>(devInit.height);
                        if (auto *r2d = rEcran->GetRender2D()) {
                            r2d->Begin(cmd, devInit.width, devInit.height);
                            r2d->DrawImage(cibleOeil[0]->GetColorResult(), { 0.f, 0.f, demiL, hautF });
                            r2d->DrawImage(cibleOeil[1]->GetColorResult(), { demiL, 0.f, demiL, hautF });
                            r2d->End();
                        }
                        rEcran->Present();
                        rEcran->EndFrame();
                    }

                    for (uint32 e = 0; e < NK_XR_EYE_COUNT; ++e) {
                        chaines[e]->ReleaseImage();
                        couche.views[e].pose = { vues[e].position, vues[e].orientation };
                        couche.views[e].fov = vues[e].fov;
                        couche.views[e].swapchain = chaines[e];
                        couche.views[e].imageIndex = idxImg[e];
                    }
                    endInfo.projection = &couche;

                    // ---------------------------------------------------------
                    // VERSION FAUTIVE (EN COMMENTAIRE — journal.txt & avant.png) :
                    // En mettant EndFrame A L'INTERIEUR de if (fs.shouldRender),
                    // la trame 6 (debut de pause) reste ouverte (debut:1, fin:0),
                    // ce qui bloque tous les WaitFrame suivants meme apres la pause !
                    //
                    // if (session->EndFrame(endInfo)) {
                    //     fin = 1;
                    // }
                    // ---------------------------------------------------------
                }

                // 6. Fin de trame HORS du test de rendu (VERSION CORRIGEE -> apres.png) :
                // Quand fs.shouldRender est faux, endInfo.projection reste nullptr
                // (zéro couche soumise), mais la trame ouverte par BeginFrame est bien close.
                if (session->EndFrame(endInfo)) {
                    fin = 1;
                }
            }
        }

        std::printf("trame : %llu, rend : %d, debut : %d, fin : %d\n",
                    static_cast<unsigned long long>(trame), rend, debut, fin);
        if (fJournal) {
            std::fprintf(fJournal, "trame : %llu, rend : %d, debut : %d, fin : %d\n",
                         static_cast<unsigned long long>(trame), rend, debut, fin);
        }

        if (trameCapture != 0 && trame == trameCapture) {
            const char *chemin = std::getenv("MASALLE_SHOT_PATH");
            if (!chemin || !*chemin) chemin = "apres.png";
            cibleOeil[0]->Capture(chemin);
        }
    }

    if (fJournal) std::fclose(fJournal);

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
