// =============================================================================
// Chapitre 04 — Exercice 25 : La lumière qui change tout
// Quatre captures à caméra fixe en ne faisant varier qu'un seul réglage du soleil
// à la fois par rapport au départ : direction, intensité, puis ombres (NK_SS_SHADOW).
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
#include <cstring>

using namespace nkentseu;
using namespace nkentseu::renderer;

static void ConfigureAppData(NkAppData &d) {
    d.appName = "Exo25Lumiere";
}
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

static NkMat4f PoserAuSol(NkVec3f taille, float x, float z) {
    return NkMat4f::Translate({x, taille.y * 0.5f, z}) * NkMat4f::Scale(taille);
}

static NkMat4f PoserSurTable(NkVec3f taille, float x, float z) {
    return NkMat4f::Translate({x, 0.75f + taille.y * 0.5f, z}) * NkMat4f::Scale(taille);
}

int nkmain(const NkEntryState &state) {
    (void)state;

    // Choix du réglage à tester : "depart", "direction", "intensite" ou "ombres"
    const char *modeEnv = std::getenv("NK_LUMIERE_MODE");
    const char *mode = (modeEnv && *modeEnv) ? modeEnv : "depart";

    // Réglage de départ du soleil directionnel
    NkLightDesc soleil;
    soleil.type = NkLightType::NK_DIRECTIONAL;
    soleil.direction = {-0.4f, -1.f, -0.3f};
    soleil.color = {1.f, 0.95f, 0.85f};
    soleil.intensity = 3.f;
    soleil.castShadow = true;

    if (std::strcmp(mode, "direction") == 0) {
        // 1er essai : seule la direction change (lumière rasante latérale)
        soleil.direction = {0.85f, -0.35f, -0.45f};
    } else if (std::strcmp(mode, "intensite") == 0) {
        // 2e essai : retour à la direction de départ, seule l'intensité change
        soleil.intensity = 0.35f;
    } else if (std::strcmp(mode, "ombres") == 0) {
        // 3e essai : retour à l'intensité de départ, seul castShadow passe à false
        soleil.castShadow = false;
    }

    NkWindowConfig winCfg;
    winCfg.title = "Chapitre 04 - La lumiere qui change tout";
    winCfg.width = 1280;
    winCfg.height = 720;
    winCfg.centered = true;
    winCfg.resizable = true;

    NkWindow window(winCfg);
    if (!window.IsValid()) return 1;

    NkDeviceInitInfo devInfo{};
    devInfo.surface = window.GetSurfaceDesc();
    devInfo.width = static_cast<uint32>(window.GetSize().width);
    devInfo.height = static_cast<uint32>(window.GetSize().height);

    NkIDevice *device = NkDeviceFactory::CreateAutoDetect(devInfo);
    if (!device || !device->IsValid()) {
        window.Close();
        return 2;
    }

    // Activation explicite de NK_SS_RENDER3D et de NK_SS_SHADOW
    NkRendererConfig cfg;
    cfg.api = device->GetApi();
    cfg.width = devInfo.width;
    cfg.height = devInfo.height;
    cfg.subsystems = NK_SS_RENDER3D | NK_SS_SHADOW;

    NkRenderer *renderer = NkRenderer::Create(device, cfg);
    if (!renderer || !renderer->Initialize()) {
        NkRenderer::Destroy(renderer);
        NkDeviceFactory::Destroy(device);
        window.Close();
        return 3;
    }

    NkRender3D *rendu3d = renderer->GetRender3D();
    rendu3d->SetIBLStrength(0.42f);
    NkMeshHandle cube = renderer->GetMeshSystem()->GetCube();
    NkMeshHandle plan = renderer->GetMeshSystem()->GetPlane();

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
    if (!capPath || !*capPath) capPath = "depart.png";

    NkOffscreenTarget cibleCapture;
    bool captureArmee = false;
    uint32 nbImages = 0;

    const float tableX = 0.60f;
    const float tableZ = 0.70f;
    const float dxPied = 1.20f * 0.5f - 0.06f * 0.5f;
    const float dzPied = 0.80f * 0.5f - 0.06f * 0.5f;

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
            od.name = "capture_lumiere";
            if (cibleCapture.Init(device, renderer->GetTextures(), od)) {
                renderer->SetFinalColorTarget(renderer->GetTextures()->GetRHIHandle(cibleCapture.GetColorResult()));
                captureArmee = true;
            }
        }

        temps += horloge.Tick().delta;
        if (!renderer->BeginFrame()) continue;

        // Caméra strictement immobile pour les quatre captures
        NkCamera3DData camData;
        camData.up = {0.f, 1.f, 0.f};
        camData.fovY = 68.f;
        camData.aspect = static_cast<float32>(W) / static_cast<float32>(H);
        camData.nearPlane = 0.05f;
        camData.farPlane = 200.f;

        NkCamera3D camera(camData);
        camera.SetPosition({-0.85f, 1.55f, -0.85f});
        camera.SetTarget({tableX - 0.10f, 0.55f, tableZ});

        NkSceneContext sctx;
        sctx.camera = camera;
        sctx.time = temps;
        sctx.lights.PushBack(soleil);

        rendu3d->BeginScene(sctx);

        auto soumettre = [&](const NkMat4f &matrice, NkVec3f teinte, float32 rugosite, bool ombre = true) {
            NkDrawCall3D dc;
            dc.mesh = cube;
            dc.transform = matrice;
            dc.aabb = NkAABB::Unit().Transformed(matrice);
            dc.tint = teinte;
            dc.roughness = rugosite;
            dc.castShadow = ombre;
            rendu3d->Submit(dc);
        };

        // Sol et plafond (les murs hors-champ derrière la caméra ne masquent pas le soleil testé)
        {
            NkDrawCall3D sol;
            sol.mesh = plan;
            sol.transform = NkMat4f::Translate({0.f, 0.f, 0.f}) * NkMat4f::Scale({4.f, 1.f, 4.f});
            sol.aabb = {{-2.f, -0.01f, -2.f}, {2.f, 0.01f, 2.f}};
            sol.tint = {0.46f, 0.43f, 0.39f};
            sol.roughness = 0.85f;
            sol.castShadow = false;
            rendu3d->Submit(sol);
        }
        soumettre(NkMat4f::Translate({0.f, 2.55f, 0.f}) * NkMat4f::Scale({4.2f, 0.10f, 4.2f}),
                  {0.82f, 0.81f, 0.78f}, 0.90f, false);

        soumettre(PoserAuSol({4.2f, 2.50f, 0.10f},  0.00f, -2.05f), {0.72f, 0.70f, 0.66f}, 0.75f, false);
        soumettre(PoserAuSol({4.2f, 2.50f, 0.10f},  0.00f,  2.05f), {0.72f, 0.70f, 0.66f}, 0.75f, false);
        soumettre(PoserAuSol({0.10f, 2.50f, 4.00f}, -2.05f, 0.00f), {0.64f, 0.67f, 0.71f}, 0.75f, false);
        soumettre(PoserAuSol({0.10f, 2.50f, 4.00f},  2.05f, 0.00f), {0.68f, 0.64f, 0.58f}, 0.75f, false);

        // Table et objets posés
        soumettre(PoserAuSol({0.06f, 0.70f, 0.06f}, tableX - dxPied, tableZ - dzPied), {0.36f, 0.22f, 0.11f}, 0.65f, true);
        soumettre(PoserAuSol({0.06f, 0.70f, 0.06f}, tableX + dxPied, tableZ - dzPied), {0.36f, 0.22f, 0.11f}, 0.65f, true);
        soumettre(PoserAuSol({0.06f, 0.70f, 0.06f}, tableX - dxPied, tableZ + dzPied), {0.36f, 0.22f, 0.11f}, 0.65f, true);
        soumettre(PoserAuSol({0.06f, 0.70f, 0.06f}, tableX + dxPied, tableZ + dzPied), {0.36f, 0.22f, 0.11f}, 0.65f, true);
        soumettre(NkMat4f::Translate({tableX, 0.725f, tableZ}) * NkMat4f::Scale({1.20f, 0.05f, 0.80f}),
                  {0.68f, 0.45f, 0.24f}, 0.55f, true);

        soumettre(PoserAuSol({0.38f, 0.34f, 0.28f}, -0.32f, 0.72f), {0.52f, 0.42f, 0.30f}, 0.70f, true);
        soumettre(PoserSurTable({0.32f, 0.06f, 0.22f}, tableX - 0.22f, tableZ - 0.04f), {0.80f, 0.22f, 0.18f}, 0.45f, true);
        soumettre(PoserSurTable({0.18f, 0.24f, 0.14f}, tableX + 0.24f, tableZ + 0.06f), {0.16f, 0.54f, 0.78f}, 0.35f, true);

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
