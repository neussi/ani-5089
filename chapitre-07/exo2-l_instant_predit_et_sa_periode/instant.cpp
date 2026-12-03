#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKTime/NkChrono.h"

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

#include <cstdio>
#include <cstdlib>

using namespace nkentseu;
using namespace nkentseu::renderer;

static void ConfigureAppData(NkAppData &d) { d.appName = "MaSalleInstant"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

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

uint64 EnvU64(const char *nom, uint64 defaut) {
    const char *t = std::getenv(nom);
    if (t == nullptr || *t == '\0') return defaut;
    return static_cast<uint64>(std::strtoull(t, nullptr, 10));
}

} // namespace

int nkmain(const NkEntryState &state) {
    (void)state;

    const uint64 hz = EnvU64("MASALLE_HZ", 72);
    const float64 periodeNs = 1e9 / static_cast<float64>(hz);
    const bool afficherVingt = (EnvU64("MASALLE_PRINT_20", 1) != 0);

    NkWindowConfig cfg;
    cfg.title = "Ma salle - Instant predit";
    cfg.width = 1280;
    cfg.height = 720;
    cfg.centered = false;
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
    od.name = "MaSalle_Cible";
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

    const uint64 imageDeSortie = EnvU64("MASALLE_EXIT", 700);
    const float64 tLancementNs = static_cast<float64>(NkChrono::Now().nanoseconds);

    float64 preditPrecedentNs = 0.0;
    float64 sommeReelMoinsPreditMs = 0.0;
    uint64 nbEcarts = 0;
    uint64 nbVingt = 0;
    uint64 image = 0;
    bool tourne = true;

    while (tourne && fenetre.IsOpen()) {
        const float64 maintenantNs = static_cast<float64>(NkChrono::Now().nanoseconds);
        const float64 preditNs = maintenantNs + periodeNs;

        if (image >= 30 && preditPrecedentNs > 0.0) {
            const float64 reelMoinsPreditMs = (maintenantNs - preditPrecedentNs) * 1e-6;

            if (afficherVingt && nbVingt < 20) {
                const float64 tMs = (maintenantNs - tLancementNs) * 1e-6;
                const float64 pMs = (preditNs - tLancementNs) * 1e-6;
                const float64 eMs = (preditNs - maintenantNs) * 1e-6;
                std::printf("maintenant = %.3f ms, predit = %.3f ms, ecart = %.3f ms\n",
                            tMs, pMs, eMs);
                ++nbVingt;
            }

            if (nbEcarts < 600) {
                sommeReelMoinsPreditMs += reelMoinsPreditMs;
                ++nbEcarts;
            }
        }
        preditPrecedentNs = preditNs;

        NkEvent *ev = nullptr;
        while (NkEvents().PollEvent(ev)) {
            if (ev->As<NkWindowCloseEvent>() != nullptr) tourne = false;
        }
        if (!tourne) break;

        if (rEcran->BeginFrame()) {
            NkICommandBuffer *cmd = rEcran->GetCmd();
            NkRender3D *r3d = renderer->GetRender3D();
            renderer->FlushGraphRebuilds();
            r3d->ResetFrame();
            if (auto *mc = renderer->GetMaterialCollection()) mc->Upload();

            NkCamera3DData cd;
            cd.position = { 0.30f, kYeux, 1.20f };
            cd.target = { -0.70f, 1.10f, -kDemi };
            cd.up = { 0.f, 1.f, 0.f };
            cd.fovY = 70.f;
            cd.aspect = static_cast<float32>(devInit.width) / static_cast<float32>(devInit.height);
            NkSceneContext sctx;
            sctx.camera = NkCamera3D(cd);
            sctx.time = static_cast<float32>(image) / 60.f;

            NkLightDesc soleil;
            soleil.type = NkLightType::NK_DIRECTIONAL;
            soleil.direction = { -0.5f, -1.f, -0.35f };
            soleil.color = { 1.f, 0.96f, 0.88f };
            soleil.intensity = 3.f;
            soleil.castShadow = false;
            sctx.lights.PushBack(soleil);

            r3d->BeginScene(sctx);
            SoumettreLaSalle(r3d, renderer->GetMeshSystem());
            if (auto *graph = renderer->GetRenderGraph()) graph->Execute(cmd);

            if (auto *r2d = rEcran->GetRender2D()) {
                r2d->DrawImage(cible->GetColorResult(),
                               { 0.f, 0.f, static_cast<float32>(devInit.width), static_cast<float32>(devInit.height) });
            }
            rEcran->Present();
            rEcran->EndFrame();
        }

        ++image;
        if (nbEcarts >= 600 || (imageDeSortie != 0 && image >= imageDeSortie)) {
            tourne = false;
        }
    }

    if (nbEcarts > 0) {
        std::printf("hz = %llu, periode = %.3f ms, reel - predit = %.3f ms\n",
                    static_cast<unsigned long long>(hz),
                    periodeNs * 1e-6,
                    sommeReelMoinsPreditMs / static_cast<float64>(nbEcarts));
        std::fflush(stdout);
    }

    NkRenderer::Destroy(renderer);
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    fenetre.Close();
    return 0;
}
