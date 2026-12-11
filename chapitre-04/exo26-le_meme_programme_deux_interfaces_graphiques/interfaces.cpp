// =============================================================================
// Chapitre 04 — Exercice 26 : Le même programme, deux interfaces graphiques
// Impose successivement NK_GFX_API_VULKAN et NK_GFX_API_SOFTWARE via CreateForApi,
// affiche NkGraphicsApiName, mesure la moyenne sur 400 images (hors préchauffage)
// et capture premiere.png puis seconde.png.
// =============================================================================
#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKTime/NkTime.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRHI/Core/NkGraphicsApi.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"

#include <chrono>
#include <iomanip>
#include <iostream>
#include <string>

using namespace nkentseu;
using namespace nkentseu::renderer;

static void ConfigureAppData(NkAppData &d) {
    d.appName = "Exo26Interfaces";
}
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

struct MesureInterface {
    std::string nom;
    double moyenneMs = 0.0;
    bool demarree = false;
    std::string messageRefus;
};

static NkMat4f PoserAuSol(NkVec3f taille, float x, float z) {
    return NkMat4f::Translate({x, taille.y * 0.5f, z}) * NkMat4f::Scale(taille);
}

static NkMat4f PoserSurTable(NkVec3f taille, float x, float z) {
    return NkMat4f::Translate({x, 0.75f + taille.y * 0.5f, z}) * NkMat4f::Scale(taille);
}

static MesureInterface TesterInterface(NkGraphicsApi apiVoulue, const char *cheminCapture) {
    MesureInterface bilan;
    bilan.nom = NkGraphicsApiName(apiVoulue);

    NkWindowConfig winCfg;
    winCfg.title = "Chapitre 04 - Deux interfaces graphiques";
    winCfg.width = 1280;
    winCfg.height = 720;
    winCfg.centered = true;
    winCfg.resizable = false;

    NkWindow window(winCfg);
    if (!window.IsValid()) {
        bilan.messageRefus = "Creation de la fenetre impossible";
        return bilan;
    }

    NkDeviceInitInfo devInfo{};
    devInfo.surface = window.GetSurfaceDesc();
    devInfo.width = static_cast<uint32>(window.GetSize().width);
    devInfo.height = static_cast<uint32>(window.GetSize().height);

    // Imposition explicite de l'interface graphique via CreateForApi
    NkIDevice *device = NkDeviceFactory::CreateForApi(apiVoulue, devInfo);
    if (!device || !device->IsValid()) {
        bilan.messageRefus = std::string("CreateForApi a refuse de demarrer pour ") + NkGraphicsApiName(apiVoulue);
        if (device) NkDeviceFactory::Destroy(device);
        window.Close();
        return bilan;
    }

    // Affichage au démarrage du nom de l'interface retenue
    const char *nomActif = NkGraphicsApiName(device->GetApi());
    std::cout << "Interface active : " << nomActif << std::endl;
    bilan.nom = nomActif;

    // Transmission explicite de la même interface au renderer (CreateForApi ne la recopie pas)
    NkRendererConfig cfg;
    cfg.api = device->GetApi();
    cfg.width = devInfo.width;
    cfg.height = devInfo.height;
    cfg.subsystems = NK_SS_RENDER3D | NK_SS_SHADOW;
    cfg.vsync = false;

    NkRenderer *renderer = NkRenderer::Create(device, cfg);
    if (!renderer || !renderer->Initialize()) {
        bilan.messageRefus = std::string("NkRenderer::Initialize a echoue pour ") + nomActif;
        NkRenderer::Destroy(renderer);
        NkDeviceFactory::Destroy(device);
        window.Close();
        return bilan;
    }
    renderer->SetFrameRateCap(0.f);

    NkRender3D *rendu3d = renderer->GetRender3D();
    rendu3d->SetIBLStrength(0.45f);
    NkMeshHandle cube = renderer->GetMeshSystem()->GetCube();
    NkMeshHandle plan = renderer->GetMeshSystem()->GetPlane();

    const uint32 W = devInfo.width;
    const uint32 H = devInfo.height;
    const float tableX = 0.60f;
    const float tableZ = 0.70f;
    const float dxPied = 1.20f * 0.5f - 0.06f * 0.5f;
    const float dzPied = 0.80f * 0.5f - 0.06f * 0.5f;

    auto dessinerSalle = [&]() {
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
        sctx.time = 0.f;

        NkLightDesc soleil;
        soleil.type = NkLightType::NK_DIRECTIONAL;
        soleil.direction = {-0.4f, -1.f, -0.3f};
        soleil.color = {1.f, 0.95f, 0.85f};
        soleil.intensity = 2.6f;
        soleil.castShadow = true;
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

        soumettre(PoserAuSol({0.06f, 0.70f, 0.06f}, tableX - dxPied, tableZ - dzPied), {0.36f, 0.22f, 0.11f}, 0.65f, true);
        soumettre(PoserAuSol({0.06f, 0.70f, 0.06f}, tableX + dxPied, tableZ - dzPied), {0.36f, 0.22f, 0.11f}, 0.65f, true);
        soumettre(PoserAuSol({0.06f, 0.70f, 0.06f}, tableX - dxPied, tableZ + dzPied), {0.36f, 0.22f, 0.11f}, 0.65f, true);
        soumettre(PoserAuSol({0.06f, 0.70f, 0.06f}, tableX + dxPied, tableZ + dzPied), {0.36f, 0.22f, 0.11f}, 0.65f, true);
        soumettre(NkMat4f::Translate({tableX, 0.725f, tableZ}) * NkMat4f::Scale({1.20f, 0.05f, 0.80f}),
                  {0.68f, 0.45f, 0.24f}, 0.55f, true);

        soumettre(PoserAuSol({0.38f, 0.34f, 0.28f}, -0.32f, 0.72f), {0.52f, 0.42f, 0.30f}, 0.70f, true);
        soumettre(PoserSurTable({0.32f, 0.06f, 0.22f}, tableX - 0.22f, tableZ - 0.04f), {0.80f, 0.22f, 0.18f}, 0.45f, true);
        soumettre(PoserSurTable({0.18f, 0.24f, 0.14f}, tableX + 0.24f, tableZ + 0.06f), {0.16f, 0.54f, 0.78f}, 0.35f, true);
    };

    // 1. Préchauffage hors chronomètre (15 images) + capture PNG avant la mesure
    NkOffscreenDesc od;
    od.width = W;
    od.height = H;
    od.hasDepth = false;
    od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
    od.readback = true;
    od.name = "capture_api";

    NkOffscreenTarget cible;
    if (cible.Init(device, renderer->GetTextures(), od)) {
        renderer->SetFinalColorTarget(renderer->GetTextures()->GetRHIHandle(cible.GetColorResult()));
        for (int i = 0; i < 6; ++i) {
            NkEvents().PollEvents();
            if (renderer->BeginFrame()) {
                dessinerSalle();
                renderer->Present();
                renderer->EndFrame();
            }
        }
        device->WaitIdle();
        cible.Capture(cheminCapture);
        renderer->SetFinalColorTarget(NkTextureHandle{});
        cible.Shutdown();
    }

    for (int i = 0; i < 10; ++i) {
        NkEvents().PollEvents();
        if (renderer->BeginFrame()) {
            dessinerSalle();
            renderer->Present();
            renderer->EndFrame();
        }
    }
    device->WaitIdle();

    // 2. Mesure stricte sur 400 images rendues vers la fenêtre (sans coût de capture PNG)
    const int nbImagesMesurees = 400;
    int rendues = 0;
    const auto tDebut = std::chrono::steady_clock::now();
    while (rendues < nbImagesMesurees) {
        NkEvents().PollEvents();
        if (!renderer->BeginFrame()) continue;
        dessinerSalle();
        renderer->Present();
        renderer->EndFrame();
        ++rendues;
    }
    device->WaitIdle();
    const auto tFin = std::chrono::steady_clock::now();

    const double totalMs = std::chrono::duration<double, std::milli>(tFin - tDebut).count();
    bilan.moyenneMs = totalMs / static_cast<double>(nbImagesMesurees);
    bilan.demarree = true;

    NkRenderer::Destroy(renderer);
    NkDeviceFactory::Destroy(device);
    window.Close();
    return bilan;
}

int nkmain(const NkEntryState &state) {
    (void)state;

    // Première interface imposée : Vulkan matériel
    const MesureInterface premiere = TesterInterface(NkGraphicsApi::NK_GFX_API_VULKAN, "premiere.png");
    if (premiere.demarree) {
        std::cout << "Premiere : " << premiere.nom << " "
                  << std::fixed << std::setprecision(2) << premiere.moyenneMs << " ms" << std::endl;
    } else {
        std::cout << "Premiere : refus " << premiere.messageRefus << std::endl;
    }

    // Seconde interface imposée : rendu logiciel sur processeur (NK_GFX_API_SOFTWARE)
    const MesureInterface seconde = TesterInterface(NkGraphicsApi::NK_GFX_API_SOFTWARE, "seconde.png");
    if (seconde.demarree) {
        std::cout << "Seconde : " << seconde.nom << " "
                  << std::fixed << std::setprecision(2) << seconde.moyenneMs << " ms" << std::endl;
    } else {
        std::cout << "Seconde : refus " << seconde.messageRefus << std::endl;
    }

    return 0;
}
