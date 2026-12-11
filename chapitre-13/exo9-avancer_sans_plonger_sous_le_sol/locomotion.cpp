#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKEvent/NkKeyboardEvent.h"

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

static void ConfigureAppData(NkAppData &d) { d.appName = "MaSalleLocomotion"; }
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

// Retrait et remise a l'echelle de la zone morte (et non simple seuillage).
float32 AxeZoneMorteRetiree(float32 valeur, float32 zoneMorte = 0.15f) noexcept {
    const float32 absVal = std::fabs(valeur);
    if (absVal < zoneMorte) {
        return 0.0f;
    }
    if (zoneMorte >= 1.0f) {
        return (valeur < 0.0f) ? -1.0f : 1.0f;
    }
    float32 t = (absVal - zoneMorte) / (1.0f - zoneMorte);
    if (t > 1.0f) {
        t = 1.0f;
    }
    return (valeur < 0.0f) ? -t : t;
}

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

void PavePose(NkRender3D *r3d, NkMeshSystem *meshes, const NkXrPose &pose,
              const NkVec3f &taille, const NkVec3f &teinte, float32 rugosite = 0.45f) {
    NkDrawCall3D dc;
    dc.mesh = meshes->GetCube();
    dc.transform = pose.ToMat4() * NkMat4f::Scale(taille);
    const NkVec3f rayon = { 0.35f, 0.35f, 0.35f };
    dc.aabb = { pose.position - rayon, pose.position + rayon };
    dc.tint = teinte;
    dc.metallic = 0.05f;
    dc.roughness = rugosite;
    r3d->Submit(dc);
}

void DessinerMain(NkRender3D *r3d, NkMeshSystem *meshes, const NkXrPose &posePaumeMonde, float32 signeCote) {
    const NkVec3f bleuPaume = { 0.18f, 0.54f, 0.88f };
    const NkVec3f bleuPoignet = { 0.12f, 0.35f, 0.64f };

    // Main tendue legerement vers l'avant dans le repere de la paume pour etre bien visible dans le champ
    NkXrPose decalPaume;
    decalPaume.position = { 0.0f, 0.04f, -0.22f };
    const NkXrPose paumeVisible = posePaumeMonde * decalPaume;
    PavePose(r3d, meshes, paumeVisible, { 0.10f, 0.036f, 0.13f }, bleuPaume, 0.4f);

    NkXrPose decalPoignet;
    decalPoignet.position = { 0.0f, -0.01f, 0.12f };
    PavePose(r3d, meshes, paumeVisible * decalPoignet, { 0.07f, 0.05f, 0.15f }, bleuPoignet, 0.5f);

    NkXrPose decalPouce;
    decalPouce.position = { -signeCote * 0.06f, 0.01f, -0.02f };
    PavePose(r3d, meshes, paumeVisible * decalPouce, { 0.032f, 0.032f, 0.06f }, bleuPaume, 0.4f);
}

void SoumettreLaSalle(NkRender3D *r3d, NkMeshSystem *meshes) {
    const NkVec3f grisMur = { 0.72f, 0.70f, 0.66f };
    const NkVec3f grisSol = { 0.42f, 0.40f, 0.37f };
    const NkVec3f dalleRepere = { 0.32f, 0.31f, 0.29f };
    const NkVec3f bois = { 0.55f, 0.38f, 0.22f };
    const NkVec3f vitre = { 0.75f, 0.85f, 0.92f };
    const NkVec3f orange = { 0.94f, 0.42f, 0.12f };

    // Plancher en dalle mince + poutres sous le plancher pour voir clairement le passage sous le sol dans regard-bas.png
    Pave(r3d, meshes, { 0.f, -0.02f, 0.f }, { kPiece, 0.04f, kPiece }, grisSol, 0.9f);
    for (int j = -3; j <= 3; ++j) {
        Pave(r3d, meshes, { 0.f, -0.06f, static_cast<float32>(j) * 0.55f },
             { kPiece, 0.04f, 0.10f }, { 0.55f, 0.36f, 0.20f }, 0.8f);
    }
    Pave(r3d, meshes, { 0.f, -0.45f, -kDemi - kMur * 0.5f }, { kPiece, 0.80f, kMur }, { 0.28f, 0.26f, 0.25f }, 0.9f);
    Pave(r3d, meshes, { -kDemi - kMur * 0.5f, -0.45f, 0.f }, { kMur, 0.80f, kPiece }, { 0.28f, 0.26f, 0.25f }, 0.9f);
    Pave(r3d, meshes, {  kDemi + kMur * 0.5f, -0.45f, 0.f }, { kMur, 0.80f, kPiece }, { 0.28f, 0.26f, 0.25f }, 0.9f);
    for (int i = -1; i <= 1; ++i) {
        Pave(r3d, meshes, { static_cast<float32>(i) * 0.80f, 0.003f, -0.45f },
             { 0.36f, 0.006f, 2.60f }, dalleRepere, 0.85f);
    }

    const float32 yMur = kPlafond * 0.5f, bord = kDemi + kMur * 0.5f;
    Pave(r3d, meshes, { 0.f, yMur, -bord }, { kPiece, kPlafond, kMur }, grisMur);
    Pave(r3d, meshes, { 0.f, yMur, bord }, { kPiece, kPlafond, kMur }, grisMur);
    Pave(r3d, meshes, { -bord, yMur, 0.f }, { kMur, kPlafond, kPiece }, grisMur);
    Pave(r3d, meshes, { bord, yMur, 0.f }, { kMur, kPlafond, kPiece }, grisMur);
    Pave(r3d, meshes, { 0.f, kPlafond + kMur * 0.5f, 0.f }, { kPiece, kMur, kPiece }, grisMur);
    Pave(r3d, meshes, { -0.75f, kPorteH * 0.5f, -kDemi + 0.02f }, { kPorteL, kPorteH, 0.04f }, bois, 0.6f);
    Pave(r3d, meshes, { -kDemi + 0.02f, kFenY, -0.90f }, { 0.04f, kFenH, kFenL }, vitre, 0.15f);
    Pave(r3d, meshes, { -kDemi + 0.02f, kFenY, 0.90f }, { 0.04f, kFenH, kFenL }, vitre, 0.15f);

    const float32 tx = 0.0f, tz = -1.35f, ep = 0.05f;
    Pave(r3d, meshes, { tx, kTableH - ep * 0.5f, tz }, { kTableL, ep, kTableP }, bois, 0.5f);
    const float32 pied = 0.06f, hp = kTableH - ep;
    for (int i = 0; i < 4; ++i) {
        const float32 dx = ((i & 1) ? 1.f : -1.f) * (kTableL * 0.5f - pied);
        const float32 dz = ((i & 2) ? 1.f : -1.f) * (kTableP * 0.5f - pied);
        Pave(r3d, meshes, { tx + dx, hp * 0.5f, tz + dz }, { pied, hp, pied }, bois, 0.6f);
    }

    Pave(r3d, meshes, { 0.0f, kTableH + 0.09f, tz + 0.12f }, { 0.18f, 0.18f, 0.18f }, orange, 0.35f);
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
    cfg.title = "Ma salle - Avancer sans plonger sous le sol";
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

    // Utilisateur assis au fond de la salle (y = 1.15 m, z = +1.65 m), regardant vers le bas (-29 deg)
    NkXrSessionDesc xrDesc{};
    xrDesc.backend = NkXrBackendType::NK_XR_BACKEND_SIMULATOR;
    xrDesc.window = &fenetre;
    xrDesc.simulator.poseFixed = true;
    xrDesc.simulator.position = { 0.0f, 1.15f, 1.65f };
    xrDesc.simulator.yawDegrees = 0.0f;
    xrDesc.simulator.pitchDegrees = -29.0f;
    xrDesc.simulator.displayHz = 60.0f;

    NkXrSession *session = NkXrSession::Create(xrDesc);
    if (!session) return 1;

    NkXrActionSet jeuActions;
    const NkXrActionHandle actDeplacer = jeuActions.CreateAction({
        "deplacer",
        NkXrActionType::NK_XR_ACTION_VEC2,
        NkXrActionUsage::NK_XR_USAGE_MOVE
    });
    const NkXrActionHandle actPaumeDroite = jeuActions.CreateAction({
        "paume_droite",
        NkXrActionType::NK_XR_ACTION_POSE,
        NkXrActionUsage::NK_XR_USAGE_GRIP_POSE
    });
    const NkXrActionHandle actPaumeGauche = jeuActions.CreateAction({
        "paume_gauche",
        NkXrActionType::NK_XR_ACTION_POSE,
        NkXrActionUsage::NK_XR_USAGE_GRIP_POSE_LEFT
    });
    session->AttachActionSet(jeuActions);

    NkRendererConfig cfgEcran = NkRendererConfig::For2D(device->GetApi(), devInit.width, devInit.height);
    cfgEcran.Enable(NK_SS_OFFSCREEN);
    NkRenderer *rEcran = NkRenderer::Create(device, cfgEcran);
    if (!rEcran || !rEcran->Initialize()) return 1;

    NkOffscreenDesc od;
    od.width = devInit.width;
    od.height = devInit.height;
    od.hasDepth = true;
    od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
    od.readable = true;
    od.readback = true;
    od.name = "MaSalle_Loco";
    NkOffscreenTarget *cible = rEcran->CreateOffscreen(od);

    NkRendererConfig cfgSalle = NkRendererConfig::ForGame(device->GetApi(), devInit.width, devInit.height);
    cfgSalle.Disable(NK_SS_RENDER2D);
    cfgSalle.Disable(NK_SS_TEXT);
    cfgSalle.Disable(NK_SS_OVERLAY);
    cfgSalle.Disable(NK_SS_VFX);
    cfgSalle.Enable(NK_SS_OFFSCREEN);
    NkRenderer *renderer = NkRenderer::Create(device, cfgSalle);
    if (!renderer || !renderer->Initialize()) return 1;
    NkPostConfig pp = renderer->GetConfig().postProcess;
    pp.ssao = false;
    renderer->SetPostConfig(pp);
    renderer->SetFinalColorTarget(rEcran->GetTextures()->GetRHIHandle(cible->GetColorResult()));

    NkXrEvent xrEv{};
    while (session->PollEvent(xrEv)) {
    }
    session->Begin();

    // Decalage de monde : on n'ecrit JAMAIS dans les poses suivies par la session !
    NkVec3f worldOffset = { 0.0f, 0.0f, 0.0f };

    const bool scenarioAuto = (EnvU64("MASALLE_SCENARIO", 0) != 0);
    const uint64 trameCapture = EnvU64("MASALLE_SHOT", 0);
    const uint64 trameSortie = EnvU64("MASALLE_EXIT", 0);
    uint64 trame = 0;
    bool tourne = true;

    while (tourne && fenetre.IsOpen()) {
        if (scenarioAuto && trame == 2) {
            // Poussee du manche vers l'avant (fleche HAUT dans le simulateur NKXR)
            NkEvents().PostEvent(NkKeyPressEvent(NkKey::NK_UP), fenetre.GetId());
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

        session->SyncActions();
        NkXrActionStateVec2 moveState{};
        session->GetActionStateVec2(actDeplacer, moveState);

        NkXrView vues[NK_XR_EYE_COUNT]{};
        session->LocateViews(NkXrSpace(NkXrSpaceType::NK_XR_SPACE_STAGE),
                             fs.predictedDisplayTime, vues);

        NkXrPose paumeDroite{};
        NkXrPose paumeGauche{};
        const bool droiteOk = session->LocateActionPose(
            actPaumeDroite, NkXrSpace(NkXrSpaceType::NK_XR_SPACE_STAGE),
            fs.predictedDisplayTime, paumeDroite);
        const bool gaucheOk = session->LocateActionPose(
            actPaumeGauche, NkXrSpace(NkXrSpaceType::NK_XR_SPACE_STAGE),
            fs.predictedDisplayTime, paumeGauche);

        // Pas de temps borne (0 .. 0.25 s) pour eviter toute teleportation sur decrochage
        float32 rawDt = static_cast<float32>(static_cast<double>(fs.predictedDisplayPeriod) * 1e-9);
        if (rawDt < 0.0f || rawDt > 0.25f) {
            rawDt = 1.0f / 60.0f;
        }
        const float32 locoDt = rawDt;

        const float32 stickX = moveState.active ? AxeZoneMorteRetiree(moveState.current.x) : 0.0f;
        const float32 stickY = moveState.active ? AxeZoneMorteRetiree(moveState.current.y) : 0.0f;

        // ---------------------------------------------------------------------
        // VERSION FAUTIVE (EN COMMENTAIRE — a servi a capturer regard-bas.png) :
        // Direction du regard et droite de l'orientation employees telles quelles.
        // En regardant ses pieds (-44 deg), pousser le manche vers l'avant fait
        // descendre worldOffset.y a chaque trame jusqu'a plonger SOUS le plancher !
        //
        // const NkVec3f naturalForward = vues[0].orientation * NkVec3f(0.f, 0.f, -1.f);
        // const NkVec3f naturalRight   = vues[0].orientation * NkVec3f(1.f, 0.f,  0.f);
        // worldOffset = worldOffset + (naturalForward * stickY + naturalRight * stickX) * (2.5f * locoDt);
        // ---------------------------------------------------------------------

        // ---------------------------------------------------------------------
        // VERSION CORRIGEE (ACTIVE -> corrige.png) :
        // 1. Aplatissement au sol (flatForward.y = 0.f)
        // 2. Garde-fou contre le regard exactement vertical (forwardLen > 1e-4f)
        // 3. Renormalisation a longueur 1
        // 4. Vecteur droite par quart de tour horizontal (-flatForward.z, 0, flatForward.x)
        // ---------------------------------------------------------------------
        NkVec3f flatForward = vues[0].orientation * NkVec3f(0.f, 0.f, -1.f);
        flatForward.y = 0.f;
        const float32 forwardLen = std::sqrt(flatForward.x * flatForward.x + flatForward.z * flatForward.z);
        if (forwardLen > 1e-4f) {
            flatForward = flatForward * (1.f / forwardLen);
            const NkVec3f flatRight(-flatForward.z, 0.f, flatForward.x);
            worldOffset = worldOffset + (flatForward * stickY + flatRight * stickX) * (2.5f * locoDt);
        }

        // Application du decalage de monde a TOUT ce qui est ancre (yeux ET mains) :
        const NkVec3f posCameraMonde = vues[0].position + worldOffset;
        paumeDroite.position = paumeDroite.position + worldOffset;
        paumeGauche.position = paumeGauche.position + worldOffset;

        if (rEcran->BeginFrame()) {
            NkICommandBuffer *cmd = rEcran->GetCmd();
            NkRender3D *r3d = renderer->GetRender3D();
            renderer->FlushGraphRebuilds();
            r3d->ResetFrame();
            if (auto *mc = renderer->GetMaterialCollection()) mc->Upload();

            const NkVec3f avant = vues[0].orientation * NkVec3f(0.f, 0.f, -1.f);
            const NkVec3f haut  = vues[0].orientation * NkVec3f(0.f, 1.f,  0.f);

            NkCamera3DData cd;
            cd.position = posCameraMonde;
            cd.target = posCameraMonde + avant;
            cd.up = haut;
            cd.fovY = 82.f;
            cd.aspect = static_cast<float32>(devInit.width) / static_cast<float32>(devInit.height);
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
            NkMeshSystem *meshes = renderer->GetMeshSystem();
            SoumettreLaSalle(r3d, meshes);
            if (droiteOk) DessinerMain(r3d, meshes, paumeDroite,  1.0f);
            if (gaucheOk) DessinerMain(r3d, meshes, paumeGauche, -1.0f);
            if (auto *graph = renderer->GetRenderGraph()) graph->Execute(cmd);

            if (auto *r2d = rEcran->GetRender2D()) {
                r2d->Begin(cmd, devInit.width, devInit.height);
                r2d->DrawImage(cible->GetColorResult(),
                               { 0.f, 0.f, static_cast<float32>(devInit.width), static_cast<float32>(devInit.height) });
                r2d->End();
            }
            rEcran->Present();
            rEcran->EndFrame();
        }

        NkXrFrameEndInfo endInfo{};
        endInfo.displayTime = fs.predictedDisplayTime;
        session->EndFrame(endInfo);

        ++trame;
        if (trameCapture != 0 && trame == trameCapture) {
            const char *chemin = std::getenv("MASALLE_SHOT_PATH");
            if (!chemin || !*chemin) chemin = "corrige.png";
            cible->Capture(chemin);
        }
        if (trameSortie != 0 && trame >= trameSortie) {
            tourne = false;
        }
    }

    session->RequestExit();
    while (session->PollEvent(xrEv)) {
    }
    session->End();
    NkXrSession::Destroy(session);
    NkRenderer::Destroy(renderer);
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    fenetre.Close();
    return 0;
}
