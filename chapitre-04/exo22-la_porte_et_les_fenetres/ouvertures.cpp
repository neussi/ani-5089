// =============================================================================
// Chapitre 04 — Exercice 22 : La porte et les fenêtres
// Porte sur le mur du fond (z < 0) et deux fenêtres sur le mur de gauche (x < 0),
// avancées de 5 mm par rapport à la face intérieure de chaque mur contre le Z-fighting.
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
    d.appName = "Exo22Ouvertures";
}
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

int nkmain(const NkEntryState &state) {
    (void)state;

    NkWindowConfig winCfg;
    winCfg.title = "Chapitre 04 - La porte et les fenetres";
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
    if (!capPath || !*capPath) capPath = "ouvertures.png";

    NkOffscreenTarget cibleCapture;
    bool captureArmee = false;
    uint32 nbImages = 0;

    // Intérieur exact de 4,00 m x 4,00 m : murs de 0,10 m d'épaisseur centrés à ±2,05 m
    // -> face intérieure du mur du fond à z = -2,05 + 0,05 = -2,00 m
    // -> face intérieure du mur de gauche à x = -2,05 + 0,05 = -2,00 m
    const float32 epaisseurMur = 0.10f;
    const float32 zMurFond = -2.05f;
    const float32 zMurEntree = 2.05f;
    const float32 xMurGauche = -2.05f;
    const float32 xMurDroite = 2.05f;

    const float32 faceIntFond = zMurFond + epaisseurMur * 0.5f;
    const float32 faceIntGauche = xMurGauche + epaisseurMur * 0.5f;

    const float32 epaisseurPanneau = 0.02f;
    // Décalage de 0,005 m (5 mm) vers l'intérieur depuis la position coplanaire
    const float32 decalage = 0.005f;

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
            od.name = "capture_ouvertures";
            if (cibleCapture.Init(device, renderer->GetTextures(), od)) {
                renderer->SetFinalColorTarget(renderer->GetTextures()->GetRHIHandle(cibleCapture.GetColorResult()));
                captureArmee = true;
            }
        }

        temps += horloge.Tick().delta;
        if (!renderer->BeginFrame()) continue;

        NkCamera3DData camData;
        camData.up = {0.f, 1.f, 0.f};
        camData.fovY = 72.f;
        camData.aspect = static_cast<float32>(W) / static_cast<float32>(H);
        camData.nearPlane = 0.05f;
        camData.farPlane = 200.f;

        NkCamera3D camera(camData);
        camera.SetPosition({1.45f, 1.70f, 1.55f});
        camera.SetTarget({-1.05f, 1.25f, -1.05f});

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

        auto soumettreCube = [&](NkVec3f centre, NkVec3f taille, NkVec3f teinte, float32 rugosite, bool ombre = true) {
            NkDrawCall3D dc;
            dc.mesh = cube;
            dc.transform = NkMat4f::Translate(centre) * NkMat4f::Scale(taille);
            dc.aabb = NkAABB::Unit().Transformed(dc.transform);
            dc.tint = teinte;
            dc.roughness = rugosite;
            dc.castShadow = ombre;
            rendu3d->Submit(dc);
        };

        // Sol (plan 4 m x 4 m à y = 0) et plafond (y = 2,50 m)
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
        soumettreCube({0.f, 2.55f, 0.f}, {4.2f, 0.10f, 4.2f}, {0.82f, 0.81f, 0.78f}, 0.90f, false);

        // Quatre murs entourant l'intérieur 4 m x 4 m, hauteur 2,50 m
        soumettreCube({0.f, 1.25f, zMurFond}, {4.2f, 2.50f, epaisseurMur}, {0.72f, 0.70f, 0.66f}, 0.75f, true);
        soumettreCube({0.f, 1.25f, zMurEntree}, {4.2f, 2.50f, epaisseurMur}, {0.72f, 0.70f, 0.66f}, 0.75f, false);
        soumettreCube({xMurGauche, 1.25f, 0.f}, {epaisseurMur, 2.50f, 4.0f}, {0.64f, 0.67f, 0.71f}, 0.75f, true);
        soumettreCube({xMurDroite, 1.25f, 0.f}, {epaisseurMur, 2.50f, 4.0f}, {0.68f, 0.64f, 0.58f}, 0.75f, true);

        // Porte : 0,90 m de large, 2,00 m de haut, 0,02 m d'épaisseur, posée au sol (y = 1,00), x = -0,70
        // Position coplanaire (face avant sur faceIntFond) : faceIntFond - epaisseurPanneau * 0.5f
        const float32 zPorte = (faceIntFond - epaisseurPanneau * 0.5f) + decalage;
        soumettreCube({-0.70f, 1.00f, zPorte}, {0.90f, 2.00f, epaisseurPanneau}, {0.42f, 0.24f, 0.12f}, 0.55f, false);

        // Deux fenêtres : 1,20 m de large (en z), 1,00 m de haut (en y), 0,02 m d'épaisseur (en x)
        // Dans le mur de gauche, centrées en z = -0,90 et z = +0,90, centre à y = 1,40 m du sol
        const float32 xFenetre = (faceIntGauche - epaisseurPanneau * 0.5f) + decalage;
        soumettreCube({xFenetre, 1.40f, -0.90f}, {epaisseurPanneau, 1.00f, 1.20f}, {0.48f, 0.74f, 0.92f}, 0.25f, false);
        soumettreCube({xFenetre, 1.40f,  0.90f}, {epaisseurPanneau, 1.00f, 1.20f}, {0.48f, 0.74f, 0.92f}, 0.25f, false);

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
