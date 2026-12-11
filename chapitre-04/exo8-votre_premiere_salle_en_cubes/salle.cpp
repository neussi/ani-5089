// =============================================================================
// Chapitre 04 — Exercice 8 : Votre première salle en cubes
// Six faces (sol en plan, plafond et quatre murs en cubes), sous-systèmes nommés.
// =============================================================================
#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKTime/NkTime.h"
#include "NKLogger/NkLog.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRHI/Core/NkGraphicsApi.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"

#include <cstdlib>
#include <iostream>

using namespace nkentseu;
using namespace nkentseu::renderer;

static void ConfigureAppData(NkAppData &d) {
    d.appName = "Exo08Salle";
}
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

int nkmain(const NkEntryState &state) {
    (void)state;

    NkWindowConfig winCfg;
    winCfg.title = "Chapitre 04 - Votre premiere salle en cubes";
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

    // Affichage au démarrage du nom lisible de l'interface graphique retenue
    const char *nomInterface = NkGraphicsApiName(device->GetApi());
    std::cout << nomInterface << std::endl;

    // Sélection explicite des seuls sous-systèmes nécessaires à la salle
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
    rendu3d->SetIBLStrength(0.55f);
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
    if (!capPath || !*capPath) capPath = "salle.png";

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
            od.name = "capture_salle";
            if (cibleCapture.Init(device, renderer->GetTextures(), od)) {
                renderer->SetFinalColorTarget(renderer->GetTextures()->GetRHIHandle(cibleCapture.GetColorResult()));
                captureArmee = true;
            }
        }

        const float32 dt = horloge.Tick().delta;
        temps += dt;

        if (!renderer->BeginFrame()) continue;

        // Caméra à hauteur d'yeux (1,70 m), plan rapproché à 5 cm (0,05 m)
        NkCamera3DData camData;
        camData.up = {0.f, 1.f, 0.f};
        camData.fovY = 70.f;
        camData.aspect = static_cast<float32>(W) / static_cast<float32>(H);
        camData.nearPlane = 0.05f;
        camData.farPlane = 200.f;

        NkCamera3D camera(camData);
        camera.SetPosition({0.f, 1.70f, 1.80f});
        camera.SetTarget({0.f, 1.25f, -2.f});

        NkSceneContext sctx;
        sctx.camera = camera;
        sctx.time = temps;

        NkLightDesc soleil;
        soleil.type = NkLightType::NK_DIRECTIONAL;
        soleil.direction = {-0.4f, -1.f, -0.3f};
        soleil.color = {1.f, 0.95f, 0.85f};
        soleil.intensity = 2.6f;
        soleil.castShadow = true;
        sctx.lights.PushBack(soleil);

        rendu3d->BeginScene(sctx);

        // 1. Sol : plan 4 m x 4 m posé à y = 0 (sans épaisseur à gérer)
        {
            NkDrawCall3D sol;
            sol.mesh = plan;
            sol.transform = NkMat4f::Translate({0.f, 0.f, 0.f}) * NkMat4f::Scale({4.f, 1.f, 4.f});
            sol.aabb = {{-2.f, -0.01f, -2.f}, {2.f, 0.01f, 2.f}};
            sol.tint = {0.42f, 0.39f, 0.35f};
            sol.roughness = 0.85f;
            sol.castShadow = false;
            rendu3d->Submit(sol);
        }

        // 2. Plafond : dalle 4 m x 4 m, épaisseur 0,10 m, bas posé à y = 2,50 m (centre à 2,55 m)
        {
            NkDrawCall3D plafond;
            plafond.mesh = cube;
            plafond.transform = NkMat4f::Translate({0.f, 2.55f, 0.f}) * NkMat4f::Scale({4.f, 0.1f, 4.f});
            plafond.aabb = NkAABB::Unit().Transformed(plafond.transform);
            plafond.tint = {0.82f, 0.81f, 0.78f};
            plafond.roughness = 0.90f;
            plafond.castShadow = false;
            rendu3d->Submit(plafond);
        }

        // 3. Mur du fond (z = -2 m, hauteur 2,50 m -> centre y = 1,25 m)
        {
            NkDrawCall3D murFond;
            murFond.mesh = cube;
            murFond.transform = NkMat4f::Translate({0.f, 1.25f, -2.f}) * NkMat4f::Scale({4.f, 2.5f, 0.1f});
            murFond.aabb = NkAABB::Unit().Transformed(murFond.transform);
            murFond.tint = {0.72f, 0.70f, 0.66f};
            murFond.roughness = 0.75f;
            rendu3d->Submit(murFond);
        }

        // 4. Mur de l'entrée (z = +2 m, hauteur 2,50 m -> centre y = 1,25 m)
        {
            NkDrawCall3D murEntree;
            murEntree.mesh = cube;
            murEntree.transform = NkMat4f::Translate({0.f, 1.25f, 2.f}) * NkMat4f::Scale({4.f, 2.5f, 0.1f});
            murEntree.aabb = NkAABB::Unit().Transformed(murEntree.transform);
            murEntree.tint = {0.72f, 0.70f, 0.66f};
            murEntree.roughness = 0.75f;
            murEntree.castShadow = false;
            rendu3d->Submit(murEntree);
        }

        // 5. Mur de gauche (x = -2 m, hauteur 2,50 m -> centre y = 1,25 m)
        {
            NkDrawCall3D murGauche;
            murGauche.mesh = cube;
            murGauche.transform = NkMat4f::Translate({-2.f, 1.25f, 0.f}) * NkMat4f::Scale({0.1f, 2.5f, 4.f});
            murGauche.aabb = NkAABB::Unit().Transformed(murGauche.transform);
            murGauche.tint = {0.62f, 0.66f, 0.72f};
            murGauche.roughness = 0.75f;
            rendu3d->Submit(murGauche);
        }

        // 6. Mur de droite (x = +2 m, hauteur 2,50 m -> centre y = 1,25 m)
        {
            NkDrawCall3D murDroite;
            murDroite.mesh = cube;
            murDroite.transform = NkMat4f::Translate({2.f, 1.25f, 0.f}) * NkMat4f::Scale({0.1f, 2.5f, 4.f});
            murDroite.aabb = NkAABB::Unit().Transformed(murDroite.transform);
            murDroite.tint = {0.68f, 0.64f, 0.58f};
            murDroite.roughness = 0.75f;
            rendu3d->Submit(murDroite);
        }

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
