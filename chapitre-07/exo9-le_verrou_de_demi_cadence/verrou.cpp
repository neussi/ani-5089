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

#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace nkentseu;
using namespace nkentseu::renderer;

static void ConfigureAppData(NkAppData &d) { d.appName = "MaSalleVerrou"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

const float32 kPiece = 4.00f;
const float32 kPlafond = 2.50f;
const float32 kMur = 0.10f;
const float32 kPorteL = 0.90f;
const float32 kPorteH = 2.00f;
const float32 kFenL = 1.20f;
const float32 kFenH = 1.00f;
const float32 kFenY = 1.40f;
const float32 kTableL = 1.20f;
const float32 kTableP = 0.80f;
const float32 kTableH = 0.75f;
const float32 kYeux = 1.70f;
const float32 kDemi = kPiece * 0.5f;

void Pave(NkRender3D *r3d, NkMeshSystem *meshes, const NkVec3f &centre,
          const NkVec3f &taille, const NkVec3f &teinte, float32 rugosite = 1.f) {
    NkDrawCall3D dc;
    dc.mesh = meshes->GetCube();
    dc.transform = NkMat4f::Translate(centre) * NkMat4f::Scale(taille);
    dc.aabb = { centre - taille * 0.5f, centre + taille * 0.5f };
    dc.tint = teinte;
    dc.metallic = 0.f;
    dc.roughness = rugosite;
    r3d->Submit(dc);
}

void SoumettreUneCopie(NkRender3D *r3d, NkMeshSystem *meshes, float32 dxCopie) {
    const NkVec3f grisMur = { 0.72f, 0.70f, 0.66f };
    const NkVec3f grisSol = { 0.38f, 0.36f, 0.34f };
    const NkVec3f bois = { 0.55f, 0.38f, 0.22f };
    const NkVec3f vitre = { 0.75f, 0.85f, 0.92f };

    {
        NkDrawCall3D dc;
        dc.mesh = meshes->GetPlane();
        dc.transform = NkMat4f::Translate({ dxCopie, 0.f, 0.f }) * NkMat4f::Scale({ kPiece, 1.f, kPiece });
        dc.aabb = { { dxCopie - kDemi, 0.f, -kDemi }, { dxCopie + kDemi, 0.f, kDemi } };
        dc.castShadow = false;
        dc.tint = grisSol;
        dc.roughness = 1.f;
        r3d->Submit(dc);
    }

    const float32 yMur = kPlafond * 0.5f;
    const float32 bord = kDemi + kMur * 0.5f;
    Pave(r3d, meshes, { dxCopie + 0.f, yMur, -bord }, { kPiece, kPlafond, kMur }, grisMur);
    Pave(r3d, meshes, { dxCopie + 0.f, yMur, bord }, { kPiece, kPlafond, kMur }, grisMur);
    Pave(r3d, meshes, { dxCopie - bord, yMur, 0.f }, { kMur, kPlafond, kPiece }, grisMur);
    Pave(r3d, meshes, { dxCopie + bord, yMur, 0.f }, { kMur, kPlafond, kPiece }, grisMur);
    Pave(r3d, meshes, { dxCopie + 0.f, kPlafond + kMur * 0.5f, 0.f }, { kPiece, kMur, kPiece }, grisMur);
    Pave(r3d, meshes, { dxCopie - 0.70f, kPorteH * 0.5f, -kDemi + 0.02f }, { kPorteL, kPorteH, 0.04f }, bois, 0.6f);
    Pave(r3d, meshes, { dxCopie - kDemi + 0.02f, kFenY, -0.90f }, { 0.04f, kFenH, kFenL }, vitre, 0.15f);
    Pave(r3d, meshes, { dxCopie - kDemi + 0.02f, kFenY, 0.90f }, { 0.04f, kFenH, kFenL }, vitre, 0.15f);

    const float32 tx = dxCopie + 0.60f, tz = 0.70f, ep = 0.05f;
    Pave(r3d, meshes, { tx, kTableH - ep * 0.5f, tz }, { kTableL, ep, kTableP }, bois, 0.5f);
    const float32 pied = 0.06f, hp = kTableH - ep;
    for (int i = 0; i < 4; ++i) {
        const float32 dx = ((i & 1) ? 1.f : -1.f) * (kTableL * 0.5f - pied);
        const float32 dz = ((i & 2) ? 1.f : -1.f) * (kTableP * 0.5f - pied);
        Pave(r3d, meshes, { tx + dx, hp * 0.5f, tz + dz }, { pied, hp, pied }, bois, 0.6f);
    }
    Pave(r3d, meshes, { dxCopie - 1.10f, 0.50f, 1.20f }, { 1.f, 1.f, 1.f }, { 0.85f, 0.80f, 0.30f }, 0.8f);
}

uint64 EnvU64(const char *nom, uint64 defaut) {
    const char *t = std::getenv(nom);
    if (t == nullptr || *t == '\0') return defaut;
    return static_cast<uint64>(std::strtoull(t, nullptr, 10));
}

float64 EnvF64(const char *nom, float64 defaut) {
    const char *t = std::getenv(nom);
    if (t == nullptr || *t == '\0') return defaut;
    return std::strtod(t, nullptr);
}

} // namespace

int nkmain(const NkEntryState &state) {
    (void)state;

    const uint64 nbCopies = EnvU64("MASALLE_COPIES", 200);
    const bool avecVerrou = (EnvU64("MASALLE_VERROU", 0) != 0);
    const float64 hzEcran = EnvF64("MASALLE_HZ", 59.96);
    const float64 deuxPeriodesNs = 2.0 * (1.0e9 / (hzEcran > 1.0 ? hzEcran : 60.0));
    const uint64 nbCibleIntervalles = EnvU64("MASALLE_NB_MESURES", 1000);

    if (EnvU64("MASALLE_PRINT_COPIES", 0) != 0) {
        std::printf("copies de la salle : %llu\n", static_cast<unsigned long long>(nbCopies));
    }

    NkWindowConfig cfg;
    cfg.title = "Ma salle - Verrou demi-cadence";
    cfg.width = 1280;
    cfg.height = 720;
    cfg.centered = true;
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
    od.readable = true;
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

    // Comme l'explique NKTime/NkChrono.h au-dessus de SleepMilliseconds :
    // 1) Sans BeginPreciseTiming(), un SleepMilliseconds court sur Windows est quantifie
    //    a ~15,5 ms ; on apparie donc BeginPreciseTiming() et EndPreciseTiming().
    // 2) Meme avec la minuterie fine (1 ms), SleepMilliseconds est entier et depasse
    //    legerement la duree demandee (~0,8 a 1,5 ms). On dort donc jusqu'a 2 ms avant
    //    l'echeance (debutImageNs + 2 * periode), puis on termine la fraction restante
    //    en relisant NkChrono::Now().nanoseconds pour tomber exactement sur deux periodes.
    if (avecVerrou) {
        NkChrono::BeginPreciseTiming();
    }

    float64 intervallesMs[2000]{};
    uint32 nbIntervalles = 0;
    float64 debutPrecedentNs = 0.0;
    uint64 image = 0;
    bool tourne = true;

    while (tourne && fenetre.IsOpen()) {
        const float64 debutImageNs = NkChrono::Now().nanoseconds;
        if (image >= 30 && nbIntervalles < nbCibleIntervalles && nbIntervalles < 2000 && debutPrecedentNs > 0.0) {
            intervallesMs[nbIntervalles++] = (debutImageNs - debutPrecedentNs) * 1.0e-6;
        }
        debutPrecedentNs = debutImageNs;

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
            cd.nearPlane = 0.05f;
            cd.farPlane = 500.f;

            NkSceneContext sctx;
            sctx.camera = NkCamera3D(cd);
            sctx.time = static_cast<float32>(image) / 60.f;
            r3d->SetIBLStrength(0.35f);

            NkLightDesc soleil;
            soleil.type = NkLightType::NK_DIRECTIONAL;
            soleil.direction = { -0.5f, -1.f, -0.35f };
            soleil.color = { 1.f, 0.96f, 0.88f };
            soleil.intensity = 3.f;
            soleil.castShadow = false;
            sctx.lights.PushBack(soleil);

            r3d->BeginScene(sctx);
            NkMeshSystem *meshes = renderer->GetMeshSystem();
            for (uint64 k = 0; k < nbCopies; ++k) {
                SoumettreUneCopie(r3d, meshes, 5.0f * static_cast<float32>(k));
            }
            if (auto *graph = renderer->GetRenderGraph()) graph->Execute(cmd);

            if (auto *r2d = rEcran->GetRender2D()) {
                r2d->Begin(cmd, devInit.width, devInit.height);
                r2d->DrawImage(cible->GetColorResult(),
                               { 0.f, 0.f, static_cast<float32>(devInit.width), static_cast<float32>(devInit.height) });
                r2d->End();
            }
            rEcran->Present();
            rEcran->EndFrame();
        }

        if (avecVerrou) {
            const float64 cibleNs = debutImageNs + deuxPeriodesNs;
            const float64 restantNs = cibleNs - NkChrono::Now().nanoseconds;
            if (restantNs > 2.0e6) {
                const int64 dormirMs = static_cast<int64>(restantNs * 1.0e-6) - 2;
                if (dormirMs > 0) {
                    NkChrono::SleepMilliseconds(dormirMs);
                }
            }
            while (NkChrono::Now().nanoseconds < cibleNs) {
            }
        }

        ++image;
        if (nbIntervalles >= nbCibleIntervalles) {
            tourne = false;
        }
    }

    if (avecVerrou) {
        NkChrono::EndPreciseTiming();
    }

    if (nbIntervalles > 0) {
        float64 somme = 0.0;
        float64 maximum = 0.0;
        for (uint32 i = 0; i < nbIntervalles; ++i) {
            somme += intervallesMs[i];
            if (intervallesMs[i] > maximum) maximum = intervallesMs[i];
        }
        const float64 moyenne = somme / static_cast<float64>(nbIntervalles);

        float64 sommeCarres = 0.0;
        for (uint32 i = 0; i < nbIntervalles; ++i) {
            const float64 d = intervallesMs[i] - moyenne;
            sommeCarres += d * d;
        }
        const float64 ecartType = std::sqrt(sommeCarres / static_cast<float64>(nbIntervalles));

        std::printf("%s : moyenne %.3f ms, ecart type %.3f ms, max %.3f ms\n",
                    avecVerrou ? "avec verrou" : "sans verrou",
                    moyenne, ecartType, maximum);
        std::fflush(stdout);
    }

    NkRenderer::Destroy(renderer);
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    fenetre.Close();
    return 0;
}
