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

#include <cstdio>
#include <cstdlib>

using namespace nkentseu;
using namespace nkentseu::math;
using namespace nkentseu::renderer;
using namespace nkentseu::xr;

static void ConfigureAppData(NkAppData &d) { d.appName = "MaSalleActif"; }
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

void DessinerMainDroite(NkRender3D *r3d, NkMeshSystem *meshes, const NkXrPose &posePaume, bool actif) {
    const NkVec3f teintePaume = actif
        ? NkVec3f{ 0.18f, 0.52f, 0.86f }
        : NkVec3f{ 0.45f, 0.47f, 0.50f };
    const NkVec3f teintePoignet = actif
        ? NkVec3f{ 0.12f, 0.34f, 0.62f }
        : NkVec3f{ 0.32f, 0.34f, 0.37f };

    PavePose(r3d, meshes, posePaume, { 0.11f, 0.038f, 0.13f }, teintePaume, 0.4f);

    NkXrPose decalPoignet;
    decalPoignet.position = { 0.0f, -0.01f, 0.11f };
    PavePose(r3d, meshes, posePaume * decalPoignet, { 0.075f, 0.055f, 0.14f }, teintePoignet, 0.5f);

    NkXrPose decalPouce;
    decalPouce.position = { -0.065f, 0.01f, -0.02f };
    PavePose(r3d, meshes, posePaume * decalPouce, { 0.035f, 0.035f, 0.065f }, teintePaume, 0.4f);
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

    const float32 tx = 0.60f, tz = -0.55f, ep = 0.05f;
    Pave(r3d, meshes, { tx, kTableH - ep * 0.5f, tz }, { kTableL, ep, kTableP }, bois, 0.5f);
    const float32 pied = 0.06f, hp = kTableH - ep;
    for (int i = 0; i < 4; ++i) {
        const float32 dx = ((i & 1) ? 1.f : -1.f) * (kTableL * 0.5f - pied);
        const float32 dz = ((i & 2) ? 1.f : -1.f) * (kTableP * 0.5f - pied);
        Pave(r3d, meshes, { tx + dx, hp * 0.5f, tz + dz }, { pied, hp, pied }, bois, 0.6f);
    }
}

uint64 EnvU64(const char *nom, uint64 defaut) {
    const char *t = std::getenv(nom);
    if (t == nullptr || *t == '\0') return defaut;
    return static_cast<uint64>(std::strtoull(t, nullptr, 10));
}

} // namespace

int nkmain(const NkEntryState &state) {
    (void)state;

    NkWindowConfig cfg;
    cfg.title = "Ma salle - Manette eteinte";
    cfg.width = 1280;
    cfg.height = 720;
    cfg.centered = true;
    cfg.vsync = true;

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

    NkRendererConfig cfgEcran = NkRendererConfig::For2D(device->GetApi(), devInit.width, devInit.height);
    cfgEcran.Enable(NK_SS_OFFSCREEN);
    NkRenderer *rEcran = NkRenderer::Create(device, cfgEcran);
    if (!rEcran || !rEcran->Initialize()) {
        NkDeviceFactory::Destroy(device);
        return 1;
    }

    NkOffscreenDesc od;
    od.width = devInit.width;
    od.height = devInit.height;
    od.hasDepth = true;
    od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
    od.readable = true;
    od.readback = true;
    od.name = "MaSalle_Actif";
    NkOffscreenTarget *cible = rEcran->CreateOffscreen(od);

    NkRendererConfig cfgSalle = NkRendererConfig::ForGame(device->GetApi(), devInit.width, devInit.height);
    cfgSalle.Disable(NK_SS_RENDER2D);
    cfgSalle.Disable(NK_SS_TEXT);
    cfgSalle.Disable(NK_SS_OVERLAY);
    cfgSalle.Disable(NK_SS_VFX);
    cfgSalle.Enable(NK_SS_OFFSCREEN);

    NkRenderer *renderer = NkRenderer::Create(device, cfgSalle);
    if (!renderer || !renderer->Initialize()) {
        NkRenderer::Destroy(rEcran);
        NkDeviceFactory::Destroy(device);
        return 1;
    }
    renderer->SetFinalColorTarget(rEcran->GetTextures()->GetRHIHandle(cible->GetColorResult()));

    NkXrSessionDesc xrDesc{};
    xrDesc.backend = NkXrBackendType::NK_XR_BACKEND_SIMULATOR;
    xrDesc.window = &fenetre;
    xrDesc.simulator.eyeHeightMeters = 1.70f;
    xrDesc.simulator.displayHz = 45.0f;

    NkXrSession *session = NkXrSession::Create(xrDesc);
    if (!session) return 1;

    NkXrActionSet jeuActions;
    const NkXrActionHandle actSaisir = jeuActions.CreateAction({
        "saisir",
        NkXrActionType::NK_XR_ACTION_BOOL,
        NkXrActionUsage::NK_XR_USAGE_GRAB
    });
    const NkXrActionHandle actPaumeDroite = jeuActions.CreateAction({
        "paume_droite",
        NkXrActionType::NK_XR_ACTION_POSE,
        NkXrActionUsage::NK_XR_USAGE_GRIP_POSE
    });

    session->AttachActionSet(jeuActions);

    NkXrEvent xrEv{};
    while (session->PollEvent(xrEv)) {
    }
    session->Begin();

    const char *cheminJournal = std::getenv("MASALLE_JOURNAL_PATH");
    std::FILE *fJournal = (cheminJournal && *cheminJournal) ? std::fopen(cheminJournal, "w") : nullptr;

    const float32 kTailleCube = 0.13f;
    const float32 kHauteurTable = kTableH + kTailleCube * 0.5f;
    NkXrPose poseCube = NkXrPose::Identity();
    poseCube.position = { 0.16f, 1.44f, -0.27f };
    NkXrPose attache = NkXrPose::Identity();
    bool tenu = false;
    bool courantPrecedent = false;
    float32 vitesseChuteY = 0.0f;

    const bool scenarioAuto = (EnvU64("MASALLE_SCENARIO", 0) != 0);
    const uint64 imageCapture = EnvU64("MASALLE_SHOT", 0);
    const uint64 imageSortie = EnvU64("MASALLE_EXIT", 0);
    uint64 tourBoucle = 0;
    uint64 numImageJournal = 0;
    bool tourne = true;

    while (tourne && fenetre.IsOpen()) {
        // Les deux premiers tours chauffent la chaine d'echange ; les 20 images
        // relevees commencent ensuite (numImageJournal = 1 .. 20).
        const uint64 prochainJournal = (tourBoucle >= 2) ? (tourBoucle - 1) : 0;
        if (scenarioAuto) {
            if (prochainJournal == 2) {
                NkEvents().PostEvent(
                    NkMouseButtonPressEvent(NkMouseButton::NK_MB_RIGHT, 640, 360),
                    fenetre.GetId());
            }
            if (prochainJournal >= 4 && prochainJournal <= 20) {
                NkEvents().PostEvent(NkMouseRawEvent(-18, -4, 0, fenetre.GetId()), fenetre.GetId());
            }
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
        NkXrActionStateBool etatBrut{};
        session->GetActionStateBool(actSaisir, etatBrut);

        NkXrPose posePaume = NkXrPose::Identity();
        const bool paumeValide = session->LocateActionPose(
            actPaumeDroite, NkXrSpace(NkXrSpaceType::NK_XR_SPACE_STAGE), fs.predictedDisplayTime, posePaume);

        if (tourBoucle >= 2) {
            ++numImageJournal;

            // Simulation de l'extinction de la manette pendant dix images (images 4 a 13) :
            // actif est force a faux, ce qui force courant a faux exactement comme sur un vrai casque.
            const bool extinctionSimulee = (numImageJournal >= 4 && numImageJournal <= 13);
            NkXrActionStateBool etat{};
            etat.active = extinctionSimulee ? false : etatBrut.active;
            etat.current = etat.active ? etatBrut.current : false;
            etat.changed = (etat.current != courantPrecedent);
            courantPrecedent = etat.current;

            const bool courant = etat.current;
            const bool change = etat.changed;
            const bool actif = etat.active;

            if (numImageJournal <= 20) {
                std::printf("image : %llu, courant : %d, change : %d, actif : %d\n",
                            static_cast<unsigned long long>(numImageJournal),
                            courant ? 1 : 0, change ? 1 : 0, actif ? 1 : 0);
                if (fJournal) {
                    std::fprintf(fJournal, "image : %llu, courant : %d, change : %d, actif : %d\n",
                                 static_cast<unsigned long long>(numImageJournal),
                                 courant ? 1 : 0, change ? 1 : 0, actif ? 1 : 0);
                }
            }

            const bool aPortee = (poseCube.position - posePaume.position).LenSq() <= 0.0625f;

            // -----------------------------------------------------------------
            // VERSION AVANT CORRECTION (a servi a capturer avant.png) :
            // Sans tester actif, des l'image 4 (courant=0, change=1, actif=0),
            // l'extinction de la manette est prise pour un relachement et le cube tombe :
            //
            // if (paumeValide && aPortee && courant && change && !tenu) {
            //     attache = posePaume.Inverted() * poseCube;
            //     tenu = true;
            // }
            // if (!courant) {
            //     tenu = false;
            // }
            // -----------------------------------------------------------------

            // -----------------------------------------------------------------
            // VERSION CORRIGEE (actif.cpp -> apres.png) :
            // On ne saisit que sur un front montant actif, et on ne lache l'objet
            // QUE si actif est vrai ET que le relachement est un vrai front (!courant && change).
            // -----------------------------------------------------------------
            if (paumeValide && aPortee && etat.active && actif && courant && change && !tenu) {
                attache = posePaume.Inverted() * poseCube;
                tenu = true;
                vitesseChuteY = 0.0f;
            }
            if (etat.active && actif && !courant && change) {
                tenu = false;
            }

            if (tenu && paumeValide) {
                poseCube = posePaume * attache;
            }

            const float32 dt = 1.0f / 45.0f;
            if (!tenu && numImageJournal >= 2) {
                vitesseChuteY -= 9.81f * dt;
                poseCube.position.y += vitesseChuteY * dt;
                if (poseCube.position.y < kHauteurTable) {
                    poseCube.position.y = kHauteurTable;
                    vitesseChuteY = 0.0f;
                }
            }
        }

        if (rEcran->BeginFrame()) {
            NkICommandBuffer *cmd = rEcran->GetCmd();
            NkRender3D *r3d = renderer->GetRender3D();
            renderer->FlushGraphRebuilds();
            r3d->ResetFrame();
            if (auto *mc = renderer->GetMaterialCollection()) mc->Upload();

            NkCamera3DData cd;
            cd.position = { -0.04f, 1.60f, 0.48f };
            cd.target = { 0.02f, 1.12f, -0.35f };
            cd.up = { 0.f, 1.f, 0.f };
            cd.fovY = 68.f;
            cd.aspect = static_cast<float32>(devInit.width) / static_cast<float32>(devInit.height);
            cd.nearPlane = 0.05f;
            cd.farPlane = 100.f;

            NkSceneContext sctx;
            sctx.camera = NkCamera3D(cd);
            sctx.time = static_cast<float32>(tourBoucle) / 60.f;
            r3d->SetIBLStrength(0.40f);

            NkLightDesc soleil;
            soleil.type = NkLightType::NK_DIRECTIONAL;
            soleil.direction = { -0.45f, -1.0f, -0.40f };
            soleil.color = { 1.f, 0.97f, 0.90f };
            soleil.intensity = 3.2f;
            soleil.castShadow = false;
            sctx.lights.PushBack(soleil);

            r3d->BeginScene(sctx);
            NkMeshSystem *meshes = renderer->GetMeshSystem();
            SoumettreLaSalle(r3d, meshes);
            if (paumeValide) {
                const bool mainActive = !(numImageJournal >= 4 && numImageJournal <= 13);
                DessinerMainDroite(r3d, meshes, posePaume, mainActive);
            }
            PavePose(r3d, meshes, poseCube, { kTailleCube, kTailleCube, kTailleCube },
                     { 0.95f, 0.42f, 0.12f }, 0.35f);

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

        ++tourBoucle;
        if (imageCapture != 0 && numImageJournal == imageCapture) {
            const char *chemin = std::getenv("MASALLE_SHOT_PATH");
            if (!chemin || !*chemin) chemin = "apres.png";
            cible->Capture(chemin);
        }
        if (imageSortie != 0 && numImageJournal >= imageSortie) {
            tourne = false;
        }
    }

    if (fJournal) {
        std::fclose(fJournal);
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
