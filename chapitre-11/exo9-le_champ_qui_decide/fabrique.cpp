#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKLogger/NkLog.h"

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

#include <cstdlib>

using namespace nkentseu;
using namespace nkentseu::renderer;
namespace nkxr = nkentseu::xr;

static void ConfigureAppData(NkAppData &d) {
    d.appName = "Exo9Fabrique";
}
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

// Seul endroit du code qui lit le champ `desc.backend`.
nkxr::NkXrSession *CreerSessionDepuisChamp(nkxr::NkXrSessionDesc &desc, bool &outRepli) {
    outRepli = false;
    switch (desc.backend) {
        case nkxr::NkXrBackendType::NK_XR_BACKEND_SIMULATOR:
            return nkxr::NkXrSession::Create(desc);
        case nkxr::NkXrBackendType::NK_XR_BACKEND_OPENXR: {
            nkxr::NkXrSession *session = nkxr::NkXrSession::Create(desc);
            if (session != nullptr) {
                return session;
            }
            logger.Warn("[Fabrique] Backend OPENXR indisponible : repli propre vers SIMULATEUR.");
            outRepli = true;
            nkxr::NkXrSessionDesc fallback = desc;
            fallback.backend = nkxr::NkXrBackendType::NK_XR_BACKEND_SIMULATOR;
            return nkxr::NkXrSession::Create(fallback);
        }
    }
    return nullptr;
}

void SoumettreScene(NkRender3D *r3d, NkMeshSystem *meshes) {
    {
        NkDrawCall3D dc;
        dc.mesh = meshes->GetPlane();
        dc.transform = NkMat4f::Scale({ 10.f, 1.f, 10.f });
        dc.aabb = { { -10.f, 0.f, -10.f }, { 10.f, 0.f, 10.f } };
        dc.castShadow = false;
        dc.tint = { 0.16f, 0.18f, 0.22f };
        dc.roughness = 0.9f;
        r3d->Submit(dc);
    }
    {
        NkDrawCall3D dc;
        dc.mesh = meshes->GetCube();
        dc.transform = NkMat4f::Translate({ 0.f, 1.0f, -2.5f }) * NkMat4f::Scale({ 0.6f, 0.6f, 0.6f });
        dc.aabb = { { -0.6f, 0.4f, -3.1f }, { 0.6f, 1.6f, -1.9f } };
        dc.tint = { 0.95f, 0.65f, 0.20f };
        dc.metallic = 0.4f;
        dc.roughness = 0.35f;
        r3d->Submit(dc);
    }
    {
        NkDrawCall3D dc;
        dc.mesh = meshes->GetSphere();
        dc.transform = NkMat4f::Translate({ 1.1f, 0.45f, -1.8f }) * NkMat4f::Scale({ 0.7f, 0.7f, 0.7f });
        dc.aabb = { { 0.7f, 0.f, -2.2f }, { 1.5f, 0.9f, -1.4f } };
        dc.tint = { 0.25f, 0.75f, 0.90f };
        dc.roughness = 0.25f;
        r3d->Submit(dc);
    }
}

} // namespace

int nkmain(const NkEntryState &state) {
    (void)state;

    const char *outEnv = std::getenv("EXO9_OUT");
    const char *capturePath = (outEnv && *outEnv) ? outEnv : "simulateur.png";

    NkWindowConfig winCfg;
    winCfg.title = "Exo9 — Le champ qui decide";
    winCfg.width = 960;
    winCfg.height = 540;
    winCfg.centered = true;
    winCfg.resizable = false;

    NkWindow fenetre(winCfg);
    if (!fenetre.IsValid()) {
        return 1;
    }

    nkxr::NkXrSessionDesc xrDesc;
    xrDesc.window = &fenetre;
    xrDesc.backend = nkxr::NkXrBackendType::NK_XR_BACKEND_SIMULATOR;

    bool repli = false;
    nkxr::NkXrSession *xrSession = CreerSessionDepuisChamp(xrDesc, repli);
    if (xrSession == nullptr) {
        fenetre.Close();
        return 2;
    }

    NkDeviceInitInfo devInfo{};
    devInfo.surface = fenetre.GetSurfaceDesc();
    devInfo.width = 960;
    devInfo.height = 540;
    NkIDevice *device = NkDeviceFactory::CreateAutoDetect(devInfo);
    if (!device || !device->IsValid()) {
        nkxr::NkXrSession::Destroy(xrSession);
        fenetre.Close();
        return 3;
    }

    NkRendererConfig cfgMain = NkRendererConfig::For2D(device->GetApi(), 960, 540);
    cfgMain.Enable(NK_SS_OFFSCREEN);
    NkRenderer *rEcran = NkRenderer::Create(device, cfgMain);

    NkRendererConfig cfg3D = NkRendererConfig::ForGame(device->GetApi(), 960, 540);
    cfg3D.Disable(NK_SS_RENDER2D);
    cfg3D.Disable(NK_SS_TEXT);
    cfg3D.Disable(NK_SS_OVERLAY);
    cfg3D.Enable(NK_SS_OFFSCREEN);
    NkRenderer *r3D = NkRenderer::Create(device, cfg3D);
    if (!rEcran || !rEcran->Initialize() || !r3D || !r3D->Initialize()) {
        if (r3D) NkRenderer::Destroy(r3D);
        if (rEcran) NkRenderer::Destroy(rEcran);
        NkDeviceFactory::Destroy(device);
        nkxr::NkXrSession::Destroy(xrSession);
        fenetre.Close();
        return 4;
    }

    NkOffscreenDesc od;
    od.width = 960;
    od.height = 540;
    od.readback = true;
    od.name = "Cible";
    NkOffscreenTarget *cible = rEcran->CreateOffscreen(od);
    r3D->SetFinalColorTarget(rEcran->GetTextures()->GetRHIHandle(cible->GetColorResult()));
    r3D->SetRenderSizeOverride(960, 540);

    xrSession->Begin();
    nkxr::NkXrSpace stage(nkxr::NkXrSpaceType::NK_XR_SPACE_STAGE);

    uint64 frameIdx = 0;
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

        nkxr::NkXrFrameState fs{};
        xrSession->WaitFrame(fs);
        xrSession->BeginFrame();

        nkxr::NkXrView views[nkxr::NK_XR_EYE_COUNT];
        xrSession->LocateViews(stage, fs.predictedDisplayTime, views);

        if (rEcran->BeginFrame()) {
            NkICommandBuffer *cmd = rEcran->GetCmd();

            NkCamera3DData cd;
            cd.position = views[0].position;
            cd.target = cd.position + nkxr::NkXrForward(views[0].orientation) * 5.0f;
            cd.up = nkxr::NkXrUp(views[0].orientation);
            cd.fovY = 70.0f;
            cd.aspect = 960.0f / 540.0f;
            cd.nearPlane = 0.05f;
            cd.farPlane = 100.0f;

            NkRender3D *r3d = r3D->GetRender3D();
            r3D->FlushGraphRebuilds();
            r3d->ResetFrame();
            if (auto *mc = r3D->GetMaterialCollection()) {
                mc->Upload();
            }

            NkSceneContext sctx;
            sctx.camera = NkCamera3D(cd);
            sctx.time = static_cast<float32>(frameIdx) / 60.0f;
            r3d->SetIBLStrength(0.35f);

            NkLightDesc soleil;
            soleil.type = NkLightType::NK_DIRECTIONAL;
            soleil.direction = { -0.5f, -1.0f, -0.35f };
            soleil.color = { 1.0f, 0.96f, 0.88f };
            soleil.intensity = 3.0f;
            soleil.castShadow = false;
            sctx.lights.PushBack(soleil);

            r3d->BeginScene(sctx);
            SoumettreScene(r3d, r3D->GetMeshSystem());
            if (auto *graph = r3D->GetRenderGraph()) {
                graph->Execute(cmd);
            }

            if (auto *r2d = rEcran->GetRender2D()) {
                r2d->Begin(cmd, 960, 540);
                r2d->DrawImage(cible->GetColorResult(), { 0.f, 0.f, 960.f, 540.f });
                r2d->End();
            }

            rEcran->Present();
            rEcran->EndFrame();
        }

        nkxr::NkXrFrameEndInfo endInfo;
        endInfo.displayTime = fs.predictedDisplayTime;
        xrSession->EndFrame(endInfo);

        ++frameIdx;
        if (frameIdx == 30) {
            cible->Capture(capturePath);
            tourne = false;
        }
    }

    xrSession->RequestExit();
    xrSession->End();
    NkRenderer::Destroy(r3D);
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    nkxr::NkXrSession::Destroy(xrSession);
    fenetre.Close();
    return 0;
}
