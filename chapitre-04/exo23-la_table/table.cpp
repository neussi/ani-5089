// =============================================================================
// Chapitre 04 — Exercice 23 : La table
// Plateau 1,20 m x 0,80 m x 0,05 m (dessus à 0,75 m -> centre y = 0,725 m),
// centré en x = 0,60 et z = 0,70, et quatre pieds 0,06 m x 0,70 m x 0,06 m (centre y = 0,35 m).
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
    d.appName = "Exo23Table";
}
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

int nkmain(const NkEntryState &state) {
    (void)state;

    NkWindowConfig winCfg;
    winCfg.title = "Chapitre 04 - La table";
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
    if (!capPath || !*capPath) capPath = "table.png";

    NkOffscreenTarget cibleCapture;
    bool captureArmee = false;
    uint32 nbImages = 0;

    // Dimensions et placement exacts de la table
    const float32 tableX = 0.60f;
    const float32 tableZ = 0.70f;
    const float32 longueurPlateau = 1.20f;
    const float32 profondeurPlateau = 0.80f;
    const float32 epaisseurPlateau = 0.05f;
    const float32 dessusPlateau = 0.75f;
    const float32 yCentrePlateau = dessusPlateau - epaisseurPlateau * 0.5f; // 0,725 m

    const float32 sectionPied = 0.06f;
    const float32 hauteurPieds = dessusPlateau - epaisseurPlateau; // 0,70 m
    const float32 yCentrePieds = hauteurPieds * 0.5f;              // 0,35 m

    // Pieds aux quatre coins, entièrement sous le plateau sans le dépasser
    const float32 dxPied = longueurPlateau * 0.5f - sectionPied * 0.5f;   // 0,57 m
    const float32 dzPied = profondeurPlateau * 0.5f - sectionPied * 0.5f; // 0,37 m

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
            od.name = "capture_table";
            if (cibleCapture.Init(device, renderer->GetTextures(), od)) {
                renderer->SetFinalColorTarget(renderer->GetTextures()->GetRHIHandle(cibleCapture.GetColorResult()));
                captureArmee = true;
            }
        }

        temps += horloge.Tick().delta;
        if (!renderer->BeginFrame()) continue;

        NkCamera3DData camData;
        camData.up = {0.f, 1.f, 0.f};
        camData.fovY = 68.f;
        camData.aspect = static_cast<float32>(W) / static_cast<float32>(H);
        camData.nearPlane = 0.05f;
        camData.farPlane = 200.f;

        // Vue depuis l'intérieur de la salle montrant la table (0,60 ; 0,70) posée au sol
        NkCamera3D camera(camData);
        camera.SetPosition({-0.85f, 1.55f, -0.85f});
        camera.SetTarget({tableX, 0.45f, tableZ});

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

        // Salle : sol, plafond et quatre murs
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
        soumettreCube({0.f, 1.25f, -2.05f}, {4.2f, 2.50f, 0.10f}, {0.72f, 0.70f, 0.66f}, 0.75f, false);
        soumettreCube({0.f, 1.25f,  2.05f}, {4.2f, 2.50f, 0.10f}, {0.72f, 0.70f, 0.66f}, 0.75f, false);
        soumettreCube({-2.05f, 1.25f, 0.f}, {0.10f, 2.50f, 4.0f}, {0.64f, 0.67f, 0.71f}, 0.75f, false);
        soumettreCube({ 2.05f, 1.25f, 0.f}, {0.10f, 2.50f, 4.0f}, {0.68f, 0.64f, 0.58f}, 0.75f, false);

        // Plateau de la table : 1,20 m x 0,05 m x 0,80 m centré en (0,60 ; 0,725 ; 0,70)
        soumettreCube({tableX, yCentrePlateau, tableZ},
                      {longueurPlateau, epaisseurPlateau, profondeurPlateau},
                      {0.68f, 0.45f, 0.24f}, 0.55f, true);

        // Quatre pieds : 0,06 m x 0,70 m x 0,06 m aux quatre coins sous le plateau (y = 0,35)
        soumettreCube({tableX - dxPied, yCentrePieds, tableZ - dzPied},
                      {sectionPied, hauteurPieds, sectionPied}, {0.36f, 0.22f, 0.11f}, 0.65f, true);
        soumettreCube({tableX + dxPied, yCentrePieds, tableZ - dzPied},
                      {sectionPied, hauteurPieds, sectionPied}, {0.36f, 0.22f, 0.11f}, 0.65f, true);
        soumettreCube({tableX - dxPied, yCentrePieds, tableZ + dzPied},
                      {sectionPied, hauteurPieds, sectionPied}, {0.36f, 0.22f, 0.11f}, 0.65f, true);
        soumettreCube({tableX + dxPied, yCentrePieds, tableZ + dzPied},
                      {sectionPied, hauteurPieds, sectionPied}, {0.36f, 0.22f, 0.11f}, 0.65f, true);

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
