// =============================================================================
// Chapitre 04 — Exercice 27 : Cent cubes, et le premier mur du réel
// Mesure sur 400 images de la cadence et de renderer->GetStats().drawCalls :
// 1) cubes soumis un par un (Submit) jusqu'au passage sous 60 img/s ;
// 2) mêmes cubes soumis en un seul appel (SubmitInstanced / NkDrawCallInstanced),
//    puis montée jusqu'au nouveau passage sous 60 img/s.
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
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"

#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>

using namespace nkentseu;
using namespace nkentseu::renderer;

static void ConfigureAppData(NkAppData &d) {
    d.appName = "Exo27Cubes";
}
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

struct MesureLot {
    int nbCubes = 0;
    uint32 drawCalls = 0;
    double cadenceFps = 0.0;
};

int nkmain(const NkEntryState &state) {
    (void)state;
    // Active le pipeline d'instanciation GPU 1-draw (EnsureInstancePipeline) dans NkRender3D
    setenv("NK_INSTANCING_GPU_1DRAW", "1", 1);

    NkWindowConfig winCfg;
    winCfg.title = "Chapitre 04 - Cent cubes et instanciation";
    winCfg.width = 1280;
    winCfg.height = 720;
    winCfg.centered = true;
    winCfg.resizable = false;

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
    cfg.subsystems = NK_SS_RENDER3D;
    cfg.shadow.enabled = false;

    NkRenderer *renderer = NkRenderer::Create(device, cfg);
    if (!renderer || !renderer->Initialize()) {
        NkRenderer::Destroy(renderer);
        NkDeviceFactory::Destroy(device);
        window.Close();
        return 3;
    }
    renderer->SetFrameRateCap(0.f);

    NkRender3D *rendu3d = renderer->GetRender3D();
    rendu3d->SetIBLStrength(0.45f);
    NkMeshHandle cube = renderer->GetMeshSystem()->GetCube();
    NkMeshHandle plan = renderer->GetMeshSystem()->GetPlane();

    const uint32 W = devInfo.width;
    const uint32 H = devInfo.height;

    auto ouvrirSceneSalle = [&]() {
        NkCamera3DData camData;
        camData.up = {0.f, 1.f, 0.f};
        camData.fovY = 70.f;
        camData.aspect = static_cast<float32>(W) / static_cast<float32>(H);
        camData.nearPlane = 0.05f;
        camData.farPlane = 200.f;

        NkCamera3D camera(camData);
        camera.SetPosition({0.f, 1.75f, 1.85f});
        camera.SetTarget({0.f, 0.70f, -0.40f});

        NkSceneContext sctx;
        sctx.camera = camera;
        sctx.time = 0.f;

        NkLightDesc soleil;
        soleil.type = NkLightType::NK_DIRECTIONAL;
        soleil.direction = {-0.4f, -1.f, -0.3f};
        soleil.color = {1.f, 0.95f, 0.85f};
        soleil.intensity = 2.6f;
        soleil.castShadow = false;
        sctx.lights.PushBack(soleil);

        rendu3d->BeginScene(sctx);

        NkDrawCall3D sol;
        sol.mesh = plan;
        sol.transform = NkMat4f::Translate({0.f, 0.f, 0.f}) * NkMat4f::Scale({4.f, 1.f, 4.f});
        sol.aabb = {{-2.f, -0.01f, -2.f}, {2.f, 0.01f, 2.f}};
        sol.tint = {0.44f, 0.41f, 0.37f};
        sol.roughness = 0.85f;
        sol.castShadow = false;
        rendu3d->Submit(sol);

        auto mur = [&](NkVec3f pos, NkVec3f taille, NkVec3f teinte) {
            NkDrawCall3D dc;
            dc.mesh = cube;
            dc.transform = NkMat4f::Translate(pos) * NkMat4f::Scale(taille);
            dc.aabb = NkAABB::Unit().Transformed(dc.transform);
            dc.tint = teinte;
            dc.roughness = 0.80f;
            dc.castShadow = false;
            rendu3d->Submit(dc);
        };
        mur({0.f, 2.55f, 0.f}, {4.2f, 0.10f, 4.2f}, {0.82f, 0.81f, 0.78f});
        mur({0.f, 1.25f, -2.05f}, {4.2f, 2.50f, 0.10f}, {0.72f, 0.70f, 0.66f});
        mur({-2.05f, 1.25f, 0.f}, {0.10f, 2.50f, 4.00f}, {0.64f, 0.67f, 0.71f});
        mur({ 2.05f, 1.25f, 0.f}, {0.10f, 2.50f, 4.00f}, {0.68f, 0.64f, 0.58f});
    };

    // Positionne le cube d'indice i sur une grille 3D régulière entièrement visible dans la salle
    auto positionCubeGrille = [](int i, int total, float &areteOut) -> NkVec3f {
        int cote = static_cast<int>(std::ceil(std::cbrt(static_cast<double>(total))));
        if (cote < 1) cote = 1;
        const int ix = i % cote;
        const int iz = (i / cote) % cote;
        const int iy = i / (cote * cote);
        const float pasXZ = 2.80f / static_cast<float>(cote);
        const float pasY = 1.50f / static_cast<float>(cote);
        areteOut = (pasXZ < pasY ? pasXZ : pasY) * 0.55f;
        if (areteOut > 0.14f) areteOut = 0.14f;
        if (areteOut < 0.015f) areteOut = 0.015f;
        const float x = -1.40f + (static_cast<float>(ix) + 0.5f) * pasXZ;
        const float z = -1.75f + (static_cast<float>(iz) + 0.5f) * pasXZ;
        const float y = 0.12f + static_cast<float>(iy) * pasY;
        return {x, y, z};
    };

    auto mesurerConfiguration = [&](int nbCubes, bool modeGroupe) -> MesureLot {
        NkDrawCallInstanced lotGroupe;
        if (modeGroupe && nbCubes > 0) {
            lotGroupe.mesh = cube;
            lotGroupe.aabb = NkAABB::Empty();
            for (int i = 0; i < nbCubes; ++i) {
                float s = 0.08f;
                const NkVec3f c = positionCubeGrille(i, nbCubes, s);
                const float demi = s * 0.5f;
                lotGroupe.transforms.PushBack(NkMat4f::Translate(c) * NkMat4f::Scale({s, s, s}));
                lotGroupe.tints.PushBack({0.78f, 0.52f, 0.28f});
                lotGroupe.aabb.Expand({c.x - demi, c.y - demi, c.z - demi});
                lotGroupe.aabb.Expand({c.x + demi, c.y + demi, c.z + demi});
            }
        }

        auto soumettreCubes = [&]() {
            if (nbCubes <= 0) return;
            if (modeGroupe) {
                rendu3d->SubmitInstanced(lotGroupe);
            } else {
                for (int i = 0; i < nbCubes; ++i) {
                    float s = 0.08f;
                    const NkVec3f c = positionCubeGrille(i, nbCubes, s);
                    const float demi = s * 0.5f;
                    NkDrawCall3D dc;
                    dc.mesh = cube;
                    dc.transform = NkMat4f::Translate(c) * NkMat4f::Scale({s, s, s});
                    dc.aabb = {{c.x - demi, c.y - demi, c.z - demi}, {c.x + demi, c.y + demi, c.z + demi}};
                    dc.tint = {0.78f, 0.52f, 0.28f};
                    dc.roughness = 0.55f;
                    dc.castShadow = true;
                    rendu3d->Submit(dc);
                }
            }
        };

        // Préchauffage hors mesure (12 images) pour stabiliser les tampons GPU
        for (int f = 0; f < 12; ++f) {
            NkEvents().PollEvents();
            if (renderer->BeginFrame()) {
                ouvrirSceneSalle();
                soumettreCubes();
                renderer->Present();
                renderer->EndFrame();
            }
        }
        device->WaitIdle();

        // Mesure stricte sur 400 images
        const int nbImages = 400;
        int rendues = 0;
        uint32 dernierDrawCalls = 0;
        const auto t0 = std::chrono::steady_clock::now();
        while (rendues < nbImages) {
            NkEvents().PollEvents();
            if (!renderer->BeginFrame()) continue;
            ouvrirSceneSalle();
            soumettreCubes();
            renderer->Present();
            renderer->EndFrame();
            dernierDrawCalls = renderer->GetStats().drawCalls;
            ++rendues;
        }
        device->WaitIdle();
        const auto t1 = std::chrono::steady_clock::now();

        const double dureeSec = std::chrono::duration<double>(t1 - t0).count();
        MesureLot m;
        m.nbCubes = nbCubes;
        m.drawCalls = dernierDrawCalls;
        m.cadenceFps = static_cast<double>(nbImages) / dureeSec;

        std::cout << (modeGroupe ? "[Groupes]  " : "[Un par un] ")
                  << "cubes=" << m.nbCubes
                  << " | drawCalls=" << m.drawCalls
                  << " | cadence=" << std::fixed << std::setprecision(1) << m.cadenceFps << " img/s"
                  << std::endl;
        return m;
    };

    const MesureLot salleSeule = mesurerConfiguration(0, false);
    const double seuilCible = (salleSeule.cadenceFps < 60.0) ? (salleSeule.cadenceFps * 0.5) : 60.0;
    std::cout << "Seuil retenu : " << std::fixed << std::setprecision(1) << seuilCible << " img/s" << std::endl;

    // 1. Recherche du seuil en soumission individuelle (Submit un par un)
    const int paliersUnParUn[] = {100, 500, 1000, 1500, 2000, 2500, 3000, 3500, 4000, 4500, 5000, 6000, 7000, 8000};
    MesureLot seuilUnParUn{};
    for (int n : paliersUnParUn) {
        seuilUnParUn = mesurerConfiguration(n, false);
        if (seuilUnParUn.cadenceFps < seuilCible) {
            break;
        }
    }

    // 2. Même nombre exact de cubes soumis d'un seul appel via SubmitInstanced
    const MesureLot memeNombreGroupe = mesurerConfiguration(seuilUnParUn.nbCubes, true);

    // 3. Recherche du nouveau seuil en soumission groupée (SubmitInstanced)
    MesureLot nouveauSeuilGroupe = memeNombreGroupe;
    int nTest = (seuilUnParUn.nbCubes < 2000) ? 2000 : (seuilUnParUn.nbCubes * 2);
    while (nouveauSeuilGroupe.cadenceFps >= seuilCible && nTest <= 250000) {
        nouveauSeuilGroupe = mesurerConfiguration(nTest, true);
        if (nouveauSeuilGroupe.cadenceFps < seuilCible) {
            break;
        }
        nTest = static_cast<int>(nTest * 1.5);
    }

    std::cout << "\n=== BILAN ===" << std::endl;
    std::cout << "Un par un : " << seuilUnParUn.nbCubes << " cubes, "
              << seuilUnParUn.drawCalls << " drawCalls, "
              << std::fixed << std::setprecision(1) << seuilUnParUn.cadenceFps << " img/s" << std::endl;
    std::cout << "Groupes : " << memeNombreGroupe.drawCalls << " drawCalls, "
              << std::fixed << std::setprecision(1) << memeNombreGroupe.cadenceFps << " img/s (pour "
              << seuilUnParUn.nbCubes << " cubes), nouveau seuil a "
              << nouveauSeuilGroupe.nbCubes << " cubes ("
              << nouveauSeuilGroupe.drawCalls << " drawCalls, "
              << std::fixed << std::setprecision(1) << nouveauSeuilGroupe.cadenceFps << " img/s)" << std::endl;

    device->WaitIdle();
    NkRenderer::Destroy(renderer);
    NkDeviceFactory::Destroy(device);
    window.Close();
    return 0;
}
