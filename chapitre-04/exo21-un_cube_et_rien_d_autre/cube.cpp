// =============================================================================
// Chapitre 04 — Exercice 21 : Un cube, et rien d'autre
// Un seul cube blanc, éclairé par un soleil directionnel, à 2 m devant la caméra.
// =============================================================================
#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKTime/NkTime.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRHI/Core/NkGraphicsApi.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"

#include <cstdlib>

using namespace nkentseu;
using namespace nkentseu::renderer;

static void ConfigureAppData(NkAppData &d) {
    d.appName = "Exo21Cube";
}
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

int nkmain(const NkEntryState &state) {
    (void)state;

    NkWindowConfig winCfg;
    winCfg.title = "Chapitre 04 - Un cube, et rien d'autre";
    winCfg.width = 1280;
    winCfg.height = 720;
    winCfg.centered = true;
    winCfg.resizable = true;

    NkWindow window(winCfg);
    if (!window.IsValid()) {
        return 1;
    }

    NkDeviceInitInfo devInfo{};
    devInfo.surface = window.GetSurfaceDesc();
    devInfo.width = static_cast<uint32>(window.GetSize().width);
    devInfo.height = static_cast<uint32>(window.GetSize().height);

    NkIDevice *device = NkDeviceFactory::CreateAutoDetect(devInfo);
    if (!device || !device->IsValid()) {
        window.Close();
        return 2;
    }

    // Seul le sous-système de dessin de maillages 3D est nécessaire ici
    NkRendererConfig cfg;
    cfg.api = device->GetApi();
    cfg.width = devInfo.width;
    cfg.height = devInfo.height;
    cfg.subsystems = NK_SS_RENDER3D;

    NkRenderer *renderer = NkRenderer::Create(device, cfg);
    if (!renderer || !renderer->Initialize()) {
        NkRenderer::Destroy(renderer);
        NkDeviceFactory::Destroy(device);
        window.Close();
        return 3;
    }

    NkRender3D *rendu3d = renderer->GetRender3D();
    rendu3d->SetIBLStrength(0.45f);
    NkMeshHandle maillageCube = renderer->GetMeshSystem()->GetCube();

    uint32 W = devInfo.width;
    uint32 H = devInfo.height;
    bool running = true;
    NkEventSystem &events = NkEvents();

    events.AddEventCallback<NkWindowCloseEvent>([&](NkWindowCloseEvent *) { running = false; });
    events.AddEventCallback<NkKeyPressEvent>([&](NkKeyPressEvent *e) {
        if (e->GetKey() == NkKey::NK_ESCAPE) running = false;
    });
    events.AddEventCallback<NkWindowResizeEvent>([&](NkWindowResizeEvent *e) {
        const uint32 w = static_cast<uint32>(e->GetWidth());
        const uint32 h = static_cast<uint32>(e->GetHeight());
        if (w > 0 && h > 0 && (w != W || h != H)) {
            W = w;
            H = h;
            renderer->OnResize(w, h);
        }
    });

    const char *capEnv = std::getenv("NK_CAPTURE");
    const uint32 capFrame = (capEnv && *capEnv) ? static_cast<uint32>(std::atoi(capEnv)) : 0u;
    const char *capPath = std::getenv("NK_CAPTURE_PATH");
    if (!capPath || !*capPath) capPath = "cube.png";

    NkOffscreenTarget cibleCapture;
    bool captureArmee = false;
    uint32 nbImages = 0;

    NkClock horloge;
    float32 temps = 0.f;

    while (running && window.IsOpen()) {
        events.PollEvents();
        if (!running) break;

        if (capFrame > 0 && !captureArmee && nbImages + 3 >= capFrame) {
            NkOffscreenDesc od;
            od.width = W;
            od.height = H;
            od.hasDepth = false;
            od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
            od.readback = true;
            od.name = "capture_cube";
            if (cibleCapture.Init(device, renderer->GetTextures(), od)) {
                renderer->SetFinalColorTarget(renderer->GetTextures()->GetRHIHandle(cibleCapture.GetColorResult()));
                captureArmee = true;
            }
        }

        temps += horloge.Tick().delta;
        if (!renderer->BeginFrame()) continue;

        // Caméra debout près de l'entrée : pos (0 ; 1,70 ; 1,5), cible (0 ; 1,40 ; -2)
        NkCamera3DData camData;
        camData.up = {0.f, 1.f, 0.f};
        camData.fovY = 70.f;
        camData.aspect = static_cast<float32>(W) / static_cast<float32>(H);
        camData.nearPlane = 0.05f;
        camData.farPlane = 200.f;

        const NkVec3f camPos = {0.f, 1.70f, 1.5f};
        const NkVec3f camCible = {0.f, 1.40f, -2.f};
        NkCamera3D camera(camData);
        camera.SetPosition(camPos);
        camera.SetTarget(camCible);

        NkSceneContext sctx;
        sctx.camera = camera;
        sctx.time = temps;

        // Soleil directionnel : direction (-0,4 ; -1 ; -0,3), couleur (1 ; 0,95 ; 0,85), intensité 3
        NkLightDesc soleil;
        soleil.type = NkLightType::NK_DIRECTIONAL;
        soleil.direction = {-0.4f, -1.f, -0.3f};
        soleil.color = {1.f, 0.95f, 0.85f};
        soleil.intensity = 3.f;
        soleil.castShadow = false;
        sctx.lights.PushBack(soleil);

        rendu3d->BeginScene(sctx);

        // Cube unitaire blanc placé exactement à 2 mètres devant la caméra
        const NkVec3f directionVue = (camCible - camPos).Normalized();
        const NkVec3f posCube = camPos + directionVue * 2.0f;

        NkDrawCall3D appelCube;
        appelCube.mesh = maillageCube;
        appelCube.transform = NkMat4f::Translate(posCube)
                            * NkMat4f::RotationY(NkAngle::FromDeg(32.f))
                            * NkMat4f::Scale({1.f, 1.f, 1.f});
        appelCube.tint = {1.f, 1.f, 1.f};
        appelCube.roughness = 0.55f;
        appelCube.metallic = 0.0f;
        appelCube.aabb = NkAABB::Unit().Transformed(appelCube.transform);
        rendu3d->Submit(appelCube);

        renderer->Present();
        renderer->EndFrame();
        ++nbImages;

        if (captureArmee && nbImages >= capFrame) {
            device->WaitIdle();
            cibleCapture.Capture(capPath);
            renderer->SetFinalColorTarget(NkTextureHandle{});
            cibleCapture.Shutdown();
            break;
        }
    }

    device->WaitIdle();
    NkRenderer::Destroy(renderer);
    NkDeviceFactory::Destroy(device);
    window.Close();
    return 0;
}
