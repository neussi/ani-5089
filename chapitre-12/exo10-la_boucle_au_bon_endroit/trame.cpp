#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKTime/NkChrono.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#define NK_RHI_VK_ENABLED
#include "NKRHI/Vulkan/NkVulkanCommandBuffer.h"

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

static void ConfigureAppData(NkAppData &d) { d.appName = "MaSalleBoucleStereo"; }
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

struct EtatScene {
    float32 distanceParcourueM = 0.0f;
    float32 vitesseMParS = 1.50f;
    uint32 misesAJourCetteTrame = 0;
};

void MettreAJourLaScene(EtatScene &etat, float32 dt) {
    etat.distanceParcourueM += etat.vitesseMParS * dt;
    ++etat.misesAJourCetteTrame;
}

NkLightDesc ConstruireSoleilCommun() {
    NkLightDesc soleil;
    soleil.type = NkLightType::NK_DIRECTIONAL;
    soleil.direction = { -0.45f, -1.0f, -0.40f };
    soleil.color = { 1.f, 0.97f, 0.90f };
    soleil.intensity = 3.2f;
    soleil.castShadow = false;
    return soleil;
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

void SoumettreLaSalle(NkRender3D *r3d, NkMeshSystem *meshes, float32 distanceCubeM) {
    const NkVec3f grisMur = { 0.72f, 0.70f, 0.66f };
    const NkVec3f grisSol = { 0.38f, 0.36f, 0.34f };
    const NkVec3f bois = { 0.55f, 0.38f, 0.22f };
    const NkVec3f vitre = { 0.75f, 0.85f, 0.92f };
    const NkVec3f vertRepere = { 0.18f, 0.75f, 0.32f };
    const NkVec3f orangeCube = { 0.95f, 0.42f, 0.12f };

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

    const float32 tx = 0.20f, tz = -0.55f, ep = 0.05f;
    Pave(r3d, meshes, { tx, kTableH - ep * 0.5f, tz }, { kTableL, ep, kTableP }, bois, 0.5f);
    const float32 pied = 0.06f, hp = kTableH - ep;
    for (int i = 0; i < 4; ++i) {
        const float32 dx = ((i & 1) ? 1.f : -1.f) * (kTableL * 0.5f - pied);
        const float32 dz = ((i & 2) ? 1.f : -1.f) * (kTableP * 0.5f - pied);
        Pave(r3d, meshes, { tx + dx, hp * 0.5f, tz + dz }, { pied, hp, pied }, bois, 0.6f);
    }

    // Repere vert de depart (-0.35 m) et repere vert d'arrivee attendue a 20 trames (+0.15 m, soit +500 mm)
    const float32 xDepart = -0.35f;
    Pave(r3d, meshes, { xDepart, kTableH + 0.01f, tz - 0.18f }, { 0.04f, 0.02f, 0.16f }, vertRepere, 0.4f);
    Pave(r3d, meshes, { xDepart + 0.50f, kTableH + 0.01f, tz - 0.18f }, { 0.04f, 0.02f, 0.16f }, vertRepere, 0.4f);

    // Cube mobile orange glissant sur la table le long de +X
    const float32 tailleCube = 0.15f;
    Pave(r3d, meshes, { xDepart + distanceCubeM, kTableH + tailleCube * 0.5f, tz },
         { tailleCube, tailleCube, tailleCube }, orangeCube, 0.35f);
}

void RendreOeil(NkRenderer *ren, NkICommandBuffer *cmd, const NkXrView &vue,
                uint32 wOeil, uint32 hOeil, const NkLightDesc &soleil,
                float32 tempsSec, float32 distanceCubeM) {
    NkRender3D *r3d = ren->GetRender3D();
    ren->FlushGraphRebuilds();
    r3d->ResetFrame();
    if (auto *mc = ren->GetMaterialCollection()) mc->Upload();

    const NkVec3f posOeil = vue.position;
    const NkVec3f avant = vue.orientation * NkVec3f(0.f, 0.f, -1.f);
    const NkVec3f haut = vue.orientation * NkVec3f(0.f, 1.f, 0.f);

    NkCamera3DData cd;
    cd.position = posOeil;
    cd.target = posOeil + avant;
    cd.up = haut;
    cd.fovY = (std::fabs(vue.fov.angleUp) + std::fabs(vue.fov.angleDown)) * (180.f / 3.14159265f);
    cd.aspect = static_cast<float32>(wOeil) / static_cast<float32>(hOeil);
    cd.nearPlane = 0.05f;
    cd.farPlane = 100.f;

    NkSceneContext sctx;
    sctx.camera = NkCamera3D(cd);
    sctx.time = tempsSec;
    r3d->SetIBLStrength(0.40f);
    sctx.lights.PushBack(soleil);

    r3d->BeginScene(sctx);
    SoumettreLaSalle(r3d, ren->GetMeshSystem(), distanceCubeM);
    if (auto *graph = ren->GetRenderGraph()) graph->Execute(cmd);
}

} // namespace

int nkmain(const NkEntryState &state) {
    (void)state;

    const char *cheminReleve = std::getenv("MASALLE_LOG_PATH");
    const char *cheminCapture = std::getenv("MASALLE_SHOT_PATH");

    NkWindowConfig cfg;
    cfg.title = "Ma salle - La boucle au bon endroit";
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
    if (!device || !device->IsValid()) return 1;

    VkDevice vkDev = static_cast<VkDevice>(device->GetNativeDevice());
    VkPhysicalDevice vkPhys = static_cast<VkPhysicalDevice>(device->GetNativePhysicalDevice());
    VkPhysicalDeviceProperties props{};
    vkGetPhysicalDeviceProperties(vkPhys, &props);
    const double nsParTick = static_cast<double>(props.limits.timestampPeriod);

    constexpr uint32 kMaxTrames = 32;
    VkQueryPoolCreateInfo qpci{};
    qpci.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
    qpci.queryType = VK_QUERY_TYPE_TIMESTAMP;
    qpci.queryCount = kMaxTrames * 2;
    VkQueryPool queryPool = VK_NULL_HANDLE;
    vkCreateQueryPool(vkDev, &qpci, nullptr, &queryPool);

    NkXrSessionDesc xrDesc{};
    xrDesc.backend = NkXrBackendType::NK_XR_BACKEND_SIMULATOR;
    xrDesc.window = &fenetre;
    xrDesc.simulator.poseFixed = true;
    xrDesc.simulator.position = { 0.15f, 1.50f, 0.55f };
    xrDesc.simulator.yawDegrees = 0.0f;
    xrDesc.simulator.pitchDegrees = -22.0f;
    xrDesc.simulator.displayHz = 60.0f;

    NkXrSession *session = NkXrSession::Create(xrDesc);
    if (!session) return 1;

    const NkXrSystemInfo sysInfo = session->GetSystemInfo();
    const uint32 wOeil = sysInfo.views[0].recommendedWidth;
    const uint32 hOeil = sysInfo.views[0].recommendedHeight;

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
        od.name = (e == 0) ? "StereoGauche" : "StereoDroite";
        cibleOeil[e] = rEcran->CreateOffscreen(od);

        NkRendererConfig cfgSalle = NkRendererConfig::ForGame(device->GetApi(), wOeil, hOeil);
        cfgSalle.Disable(NK_SS_RENDER2D);
        cfgSalle.Disable(NK_SS_TEXT);
        cfgSalle.Disable(NK_SS_OVERLAY);
        cfgSalle.Disable(NK_SS_VFX);
        cfgSalle.Enable(NK_SS_OFFSCREEN);
        rendererOeil[e] = NkRenderer::Create(device, cfgSalle);
        rendererOeil[e]->Initialize();
        rendererOeil[e]->SetRenderSizeOverride(wOeil, hOeil);
        rendererOeil[e]->SetFinalColorTarget(rEcran->GetTextures()->GetRHIHandle(cibleOeil[e]->GetColorResult()));
    }

    NkXrEvent xrEv{};
    while (session->PollEvent(xrEv)) {
    }
    session->Begin();

    constexpr uint32 kChauffe = 6;
    constexpr uint32 kNbReleves = 20;
    const float32 dt = 1.0f / 60.0f;

    EtatScene etat{};
    long long releveCpuUs[kNbReleves]{};
    uint32 releveScene[kNbReleves]{};
    long long relevePosMm[kNbReleves]{};

    for (uint32 tour = 0; tour < kChauffe + kNbReleves && fenetre.IsOpen(); ++tour) {
        NkEvent *ev = nullptr;
        while (NkEvents().PollEvent(ev)) {
        }
        while (session->PollEvent(xrEv)) {
        }

        const bool enMesure = (tour >= kChauffe);
        if (tour == kChauffe) {
            etat.distanceParcourueM = 0.0f;
        }
        etat.misesAJourCetteTrame = 0;

        const uint64 cpuAvantNs = NkChrono::Now().nanoseconds;

        NkXrFrameState fs{};
        if (!session->WaitFrame(fs)) break;
        session->BeginFrame();

        NkXrView vues[NK_XR_EYE_COUNT]{};
        session->LocateViews(NkXrSpace(NkXrSpaceType::NK_XR_SPACE_STAGE), fs.predictedDisplayTime, vues);

        if (rEcran->BeginFrame()) {
            NkICommandBuffer *cmd = rEcran->GetCmd();
            VkCommandBuffer vkCmd = static_cast<NkVulkanCommandBuffer *>(cmd)->GetVkCommandBuffer();

            vkCmdResetQueryPool(vkCmd, queryPool, tour * 2, 2);
            vkCmdWriteTimestamp(vkCmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, queryPool, tour * 2);

            // -----------------------------------------------------------------
            // VERSION FAUTIVE (EN COMMENTAIRE — a servi pour avant.txt et avant.png) :
            // La boucle des deux yeux englobe TOUT, y compris MettreAJourLaScene(dt)
            // et la preparation commune : scene vaut 2 et le cube avance deux fois trop vite !
            //
            // for (uint32 e = 0; e < NK_XR_EYE_COUNT; ++e) {
            //     if (enMesure) {
            //         MettreAJourLaScene(etat, dt);
            //     }
            //     const NkLightDesc soleil = ConstruireSoleilCommun();
            //     RendreOeil(rendererOeil[e], cmd, vues[e], wOeil, hOeil,
            //                soleil, static_cast<float32>(tour) * dt, etat.distanceParcourueM);
            // }
            // -----------------------------------------------------------------

            // -----------------------------------------------------------------
            // VERSION CORRIGEE (apres.txt) :
            // Tout ce qui ne depend pas du point de vue sort de la boucle des yeux.
            // -----------------------------------------------------------------
            if (enMesure) {
                MettreAJourLaScene(etat, dt); // une seule fois par trame (scene = 1)
            }
            const NkLightDesc soleil = ConstruireSoleilCommun(); // une seule fois par trame
            for (uint32 e = 0; e < NK_XR_EYE_COUNT; ++e) {
                RendreOeil(rendererOeil[e], cmd, vues[e], wOeil, hOeil,
                           soleil, static_cast<float32>(tour) * dt, etat.distanceParcourueM);
            }

            vkCmdWriteTimestamp(vkCmd, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, queryPool, tour * 2 + 1);

            const float32 demiL = static_cast<float32>(devInit.width) * 0.5f;
            const float32 hautF = static_cast<float32>(devInit.height);
            if (auto *r2d = rEcran->GetRender2D()) {
                r2d->Begin(cmd, devInit.width, devInit.height);
                r2d->DrawImage(cibleOeil[0]->GetColorResult(), { 0.f, 0.f, demiL, hautF });
                r2d->DrawImage(cibleOeil[1]->GetColorResult(), { demiL, 0.f, demiL, hautF });
                r2d->End();
            }

            const uint64 cpuApresNs = NkChrono::Now().nanoseconds;
            if (enMesure) {
                const uint32 idx = tour - kChauffe;
                releveCpuUs[idx] = static_cast<long long>((cpuApresNs - cpuAvantNs) / 1000ULL);
                releveScene[idx] = etat.misesAJourCetteTrame;
                relevePosMm[idx] = static_cast<long long>(std::llround(etat.distanceParcourueM * 1000.0f));
            }

            rEcran->Present();
            rEcran->EndFrame();
        }

        NkXrFrameEndInfo endInfo{};
        endInfo.displayTime = fs.predictedDisplayTime;
        session->EndFrame(endInfo);

        if (cheminCapture && *cheminCapture && tour == (kChauffe + kNbReleves - 1)) {
            cibleOeil[0]->Capture(cheminCapture);
        }
    }

    device->WaitIdle();
    std::FILE *fOut = (cheminReleve && *cheminReleve) ? std::fopen(cheminReleve, "w") : nullptr;
    for (uint32 idx = 0; idx < kNbReleves; ++idx) {
        const uint32 tour = kChauffe + idx;
        uint64 ticks[2] = { 0, 0 };
        long long gpuUs = 0;
        if (vkGetQueryPoolResults(vkDev, queryPool, tour * 2, 2,
                                  sizeof(ticks), ticks, sizeof(uint64),
                                  VK_QUERY_RESULT_64_BIT) == VK_SUCCESS && ticks[1] >= ticks[0]) {
            gpuUs = static_cast<long long>(std::llround(static_cast<double>(ticks[1] - ticks[0]) * nsParTick * 1e-3));
        }
        std::printf("trame : %u, gpu : %lld, cpu : %lld, scene : %u, position : %lld\n",
                    idx + 1, gpuUs, releveCpuUs[idx], releveScene[idx], relevePosMm[idx]);
        if (fOut) {
            std::fprintf(fOut, "trame : %u, gpu : %lld, cpu : %lld, scene : %u, position : %lld\n",
                         idx + 1, gpuUs, releveCpuUs[idx], releveScene[idx], relevePosMm[idx]);
        }
    }
    if (fOut) std::fclose(fOut);

    session->RequestExit();
    while (session->PollEvent(xrEv)) {
    }
    session->End();
    NkXrSession::Destroy(session);

    vkDestroyQueryPool(vkDev, queryPool, nullptr);
    for (uint32 e = 0; e < NK_XR_EYE_COUNT; ++e) {
        NkRenderer::Destroy(rendererOeil[e]);
    }
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    fenetre.Close();
    return 0;
}
