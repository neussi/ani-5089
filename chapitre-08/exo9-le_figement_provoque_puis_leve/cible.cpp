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

#include <cstdio>
#include <cstdlib>

using namespace nkentseu;
using namespace nkentseu::renderer;

static void ConfigureAppData(NkAppData &d) {
    d.appName = "Exo9Cible";
}
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

constexpr uint32 kWinW = 960;
constexpr uint32 kWinH = 540;
constexpr uint32 kCibleW = 480; // plus petite que la fenetre
constexpr uint32 kCibleH = 270;

void SoumettreCube(NkRender3D *r3d, NkMeshSystem *meshes) {
    NkDrawCall3D dc;
    dc.mesh = meshes->GetCube();
    dc.transform = NkMat4f::Translate({ 0.f, 0.8f, -2.5f }) * NkMat4f::Scale({ 0.7f, 0.7f, 0.7f });
    dc.aabb = { { -0.7f, 0.1f, -3.2f }, { 0.7f, 1.5f, -1.8f } };
    dc.tint = { 0.9f, 0.55f, 0.2f };
    dc.roughness = 0.4f;
    r3d->Submit(dc);
}

} // namespace

int nkmain(const NkEntryState &state) {
    (void)state;

    const char *logPathEnv = std::getenv("EXO9_LOG");
    const char *logPath = (logPathEnv && *logPathEnv) ? logPathEnv : "apres.txt";
    const bool omettreTaille = (std::getenv("EXO9_OMETTRE_TAILLE") != nullptr);
    const int maxFrames = std::getenv("EXO9_MAX_FRAMES") ? std::atoi(std::getenv("EXO9_MAX_FRAMES")) : 15;

    NkWindowConfig winCfg;
    winCfg.title = "Exo9 — Cible hors ecran";
    winCfg.width = kWinW;
    winCfg.height = kWinH;
    winCfg.centered = true;

    NkWindow fenetre(winCfg);
    if (!fenetre.IsValid()) {
        return 1;
    }

    NkDeviceInitInfo devInfo{};
    devInfo.surface = fenetre.GetSurfaceDesc();
    devInfo.width = kWinW;
    devInfo.height = kWinH;
    devInfo.api = NkGraphicsApi::NK_GFX_API_VULKAN;
    NkIDevice *device = NkDeviceFactory::CreateForApi(NkGraphicsApi::NK_GFX_API_VULKAN, devInfo);
    if (!device || !device->IsValid()) {
        device = NkDeviceFactory::CreateAutoDetect(devInfo);
    }
    if (!device || !device->IsValid()) {
        fenetre.Close();
        return 2;
    }

    NkRendererConfig cfgMain = NkRendererConfig::For2D(device->GetApi(), kWinW, kWinH);
    cfgMain.Enable(NK_SS_OFFSCREEN);
    NkRenderer *rEcran = NkRenderer::Create(device, cfgMain);

    NkRendererConfig cfgOeil = NkRendererConfig::ForGame(device->GetApi(), kWinW, kWinH);
    cfgOeil.Disable(NK_SS_RENDER2D);
    cfgOeil.Disable(NK_SS_TEXT);
    cfgOeil.Disable(NK_SS_OVERLAY);
    cfgOeil.Disable(NK_SS_VFX);
    cfgOeil.Enable(NK_SS_OFFSCREEN);
    NkRenderer *rOeil = NkRenderer::Create(device, cfgOeil);

    if (!rEcran || !rEcran->Initialize() || !rOeil || !rOeil->Initialize()) {
        if (rOeil) NkRenderer::Destroy(rOeil);
        if (rEcran) NkRenderer::Destroy(rEcran);
        NkDeviceFactory::Destroy(device);
        fenetre.Close();
        return 3;
    }

    NkOffscreenDesc od;
    od.width = kCibleW;
    od.height = kCibleH;
    od.readback = false;
    od.name = "CiblePetite";
    NkOffscreenTarget *cible = rEcran->CreateOffscreen(od);

    // Les deux appels obligatoires pour relier le renderer a une cible hors ecran :
    rOeil->SetFinalColorTarget(rEcran->GetTextures()->GetRHIHandle(cible->GetColorResult()));
    if (!omettreTaille) {
        rOeil->SetRenderSizeOverride(kCibleW, kCibleH);
    }

    std::FILE *fLog = std::fopen(logPath, "w");
    int image = 0;
    bool tourne = true;

    while (tourne && fenetre.IsOpen()) {
        NkEvent *ev = nullptr;
        while (NkEvents().PollEvent(ev)) {
            if (ev->As<NkWindowCloseEvent>() != nullptr) {
                tourne = false;
            }
        }
        if (!tourne) {
            break;
        }

        if (rEcran->BeginFrame()) {
            NkICommandBuffer *cmd = rEcran->GetCmd();

            NkCamera3DData cd;
            cd.position = { 0.f, 1.2f, 0.f };
            cd.target = { 0.f, 0.8f, -2.5f };
            cd.up = { 0.f, 1.f, 0.f };
            cd.fovY = 70.f;
            cd.aspect = static_cast<float32>(kCibleW) / static_cast<float32>(kCibleH);
            cd.nearPlane = 0.05f;
            cd.farPlane = 100.f;

            NkRender3D *r3d = rOeil->GetRender3D();
            rOeil->FlushGraphRebuilds();
            r3d->ResetFrame();
            if (auto *mc = rOeil->GetMaterialCollection()) {
                mc->Upload();
            }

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
            SoumettreCube(r3d, rOeil->GetMeshSystem());
            if (auto *graph = rOeil->GetRenderGraph()) {
                graph->Execute(cmd);
            }

            if (auto *r2d = rEcran->GetRender2D()) {
                r2d->Begin(cmd, kWinW, kWinH);
                r2d->DrawImage(cible->GetColorResult(),
                               { 0.f, 0.f, static_cast<float32>(kWinW), static_cast<float32>(kWinH) });
                r2d->End();
            }

            rEcran->Present();
            rEcran->EndFrame();

            ++image;
            if (fLog) {
                std::fprintf(fLog, "image : %d, etat : dessinee\n", image);
                std::fflush(fLog);
            }
        }

        if (maxFrames > 0 && image >= maxFrames) {
            tourne = false;
        }
    }

    if (fLog) {
        std::fclose(fLog);
    }
    NkRenderer::Destroy(rOeil);
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    fenetre.Close();
    return 0;
}
