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

#include "NKXR/NKXR.h"

#include <cstdio>

using namespace nkentseu;
using namespace nkentseu::renderer;
namespace nkxr = nkentseu::xr;

static void ConfigureAppData(NkAppData &d) {
    d.appName = "Exo10DeuxChaines";
}
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

constexpr uint32 kNbAnneau = 3u;

struct CiblesOeil {
    NkOffscreenTarget *cibles[kNbAnneau]{};
};

void SoumettreSceneSimple(NkRender3D *r3d, NkMeshSystem *meshes) {
    NkDrawCall3D dc;
    dc.mesh = meshes->GetCube();
    dc.transform = NkMat4f::Translate({ 0.f, 1.0f, -2.5f }) * NkMat4f::Scale({ 0.6f, 0.6f, 0.6f });
    dc.aabb = { { -0.6f, 0.4f, -3.1f }, { 0.6f, 1.6f, -1.9f } };
    dc.tint = { 0.3f, 0.75f, 0.95f };
    dc.roughness = 0.4f;
    r3d->Submit(dc);
}

void CreerEtEnregistrerOeil(nkxr::NkXrSession *session,
                            NkRenderer *rEcran,
                            nkxr::NkXrEye eye,
                            const char *nom,
                            uint32 w,
                            uint32 h,
                            nkxr::NkXrSwapchain *&outChain,
                            CiblesOeil &outCibles,
                            std::FILE *fResize,
                            bool journaliser) {
    nkxr::NkXrSwapchainDesc scDesc;
    scDesc.width = w;
    scDesc.height = h;
    scDesc.imageCount = kNbAnneau;
    scDesc.eye = eye;
    scDesc.name = nom;

    outChain = session->CreateSwapchain(scDesc);
    if (journaliser && fResize) {
        std::fprintf(fResize, "RECREE chaine %s (%ux%u, %u images)\n", nom, w, h, kNbAnneau);
    }

    for (uint32 i = 0u; i < kNbAnneau; ++i) {
        NkOffscreenDesc od;
        od.width = w;
        od.height = h;
        od.readback = false;
        od.name = nom;
        outCibles.cibles[i] = rEcran->CreateOffscreen(od);
        const uint64 handleOpaque = static_cast<uint64>(outCibles.cibles[i]->GetColorResult().id);
        outChain->SetImageNative(i, handleOpaque);
    }
    if (journaliser && fResize) {
        std::fprintf(fResize, "REENREGISTRE poignees %s (%u images)\n", nom, kNbAnneau);
    }
}

void DetruireOeil(nkxr::NkXrSession *session,
                  NkRenderer *rEcran,
                  const char *nom,
                  nkxr::NkXrSwapchain *&chain,
                  CiblesOeil &cibles,
                  std::FILE *fResize) {
    session->DestroySwapchain(chain);
    if (fResize) {
        std::fprintf(fResize, "DETRUIT chaine %s\n", nom);
    }
    for (uint32 i = 0u; i < kNbAnneau; ++i) {
        if (cibles.cibles[i] != nullptr) {
            rEcran->DestroyOffscreen(cibles.cibles[i]);
            cibles.cibles[i] = nullptr;
        }
    }
    if (fResize) {
        std::fprintf(fResize, "DETRUIT cibles hors ecran %s\n", nom);
    }
}

} // namespace

int nkmain(const NkEntryState &state) {
    (void)state;

    uint32 winW = 960;
    uint32 winH = 540;

    NkWindowConfig winCfg;
    winCfg.title = "Exo10 — Deux chaines, deux yeux et redimensionnement";
    winCfg.width = winW;
    winCfg.height = winH;
    winCfg.centered = true;
    winCfg.resizable = true;

    NkWindow fenetre(winCfg);
    if (!fenetre.IsValid()) {
        return 1;
    }

    nkxr::NkXrSessionDesc xrDesc;
    xrDesc.window = &fenetre;
    nkxr::NkXrSession *session = nkxr::NkXrSession::Create(xrDesc);
    if (!session) {
        fenetre.Close();
        return 2;
    }

    NkDeviceInitInfo devInfo{};
    devInfo.surface = fenetre.GetSurfaceDesc();
    devInfo.width = winW;
    devInfo.height = winH;
    NkIDevice *device = NkDeviceFactory::CreateAutoDetect(devInfo);
    if (!device || !device->IsValid()) {
        nkxr::NkXrSession::Destroy(session);
        fenetre.Close();
        return 3;
    }

    NkRendererConfig cfgMain = NkRendererConfig::For2D(device->GetApi(), winW, winH);
    cfgMain.Enable(NK_SS_OFFSCREEN);
    NkRenderer *rEcran = NkRenderer::Create(device, cfgMain);

    NkRendererConfig cfgOeil = NkRendererConfig::ForGame(device->GetApi(), winW / 2u, winH);
    cfgOeil.Disable(NK_SS_RENDER2D);
    cfgOeil.Disable(NK_SS_TEXT);
    cfgOeil.Disable(NK_SS_OVERLAY);
    cfgOeil.Enable(NK_SS_OFFSCREEN);
    NkRenderer *rGauche = NkRenderer::Create(device, cfgOeil);
    NkRenderer *rDroit = NkRenderer::Create(device, cfgOeil);

    if (!rEcran || !rEcran->Initialize() ||
        !rGauche || !rGauche->Initialize() ||
        !rDroit || !rDroit->Initialize()) {
        if (rDroit) NkRenderer::Destroy(rDroit);
        if (rGauche) NkRenderer::Destroy(rGauche);
        if (rEcran) NkRenderer::Destroy(rEcran);
        NkDeviceFactory::Destroy(device);
        nkxr::NkXrSession::Destroy(session);
        fenetre.Close();
        return 4;
    }

    std::FILE *fTrace = std::fopen("trace.txt", "w");
    std::FILE *fResize = std::fopen("resize.txt", "w");

    uint32 eyeW = winW / 2u;
    uint32 eyeH = winH;

    nkxr::NkXrSwapchain *chaineGauche = nullptr;
    nkxr::NkXrSwapchain *chaineDroite = nullptr;
    CiblesOeil ciblesGauche{};
    CiblesOeil ciblesDroite{};

    CreerEtEnregistrerOeil(session, rEcran, nkxr::NkXrEye::NK_XR_EYE_LEFT, "oeil_gauche",
                           eyeW, eyeH, chaineGauche, ciblesGauche, fResize, false);
    CreerEtEnregistrerOeil(session, rEcran, nkxr::NkXrEye::NK_XR_EYE_RIGHT, "oeil_droit",
                           eyeW, eyeH, chaineDroite, ciblesDroite, fResize, false);

    session->Begin();
    nkxr::NkXrSpace stage(nkxr::NkXrSpaceType::NK_XR_SPACE_STAGE);

    auto reconstruireSurResize = [&](uint32 newW, uint32 newH) {
        winW = newW;
        winH = newH;
        eyeW = winW / 2u;
        eyeH = winH;
        if (fResize) {
            std::fprintf(fResize, "REDIMENSIONNE fenetre -> %ux%u (oeil %ux%u)\n", winW, winH, eyeW, eyeH);
        }
        DetruireOeil(session, rEcran, "oeil_gauche", chaineGauche, ciblesGauche, fResize);
        DetruireOeil(session, rEcran, "oeil_droit", chaineDroite, ciblesDroite, fResize);
        CreerEtEnregistrerOeil(session, rEcran, nkxr::NkXrEye::NK_XR_EYE_LEFT, "oeil_gauche",
                               eyeW, eyeH, chaineGauche, ciblesGauche, fResize, true);
        CreerEtEnregistrerOeil(session, rEcran, nkxr::NkXrEye::NK_XR_EYE_RIGHT, "oeil_droit",
                               eyeW, eyeH, chaineDroite, ciblesDroite, fResize, true);
    };

    for (int img = 1; img <= 32 && fenetre.IsOpen(); ++img) {
        // Declencher un vrai redimensionnement de la fenetre a mi-parcours
        if (img == 16) {
            fenetre.SetSize({ 1024, 576 });
            reconstruireSurResize(1024u, 576u);
        }

        NkEvent *ev = nullptr;
        while (NkEvents().PollEvent(ev)) {
            if (ev->As<NkWindowCloseEvent>() != nullptr) {
                fenetre.Close();
            }
        }
        if (!fenetre.IsOpen()) {
            break;
        }

        nkxr::NkXrFrameState fs{};
        session->WaitFrame(fs);
        session->BeginFrame();

        nkxr::NkXrView views[nkxr::NK_XR_EYE_COUNT];
        session->LocateViews(stage, fs.predictedDisplayTime, views);

        // Temps 1 : AcquireImage sur chaque chaine separee
        uint32 idxG = 0u;
        uint32 idxD = 0u;
        chaineGauche->AcquireImage(idxG);
        chaineDroite->AcquireImage(idxD);

        if (rEcran->BeginFrame()) {
            NkICommandBuffer *cmd = rEcran->GetCmd();

            auto dessinerOeil = [&](NkRenderer *rOeil, NkOffscreenTarget *cible, const nkxr::NkXrView &vue) {
                rOeil->SetFinalColorTarget(rEcran->GetTextures()->GetRHIHandle(cible->GetColorResult()));
                rOeil->SetRenderSizeOverride(eyeW, eyeH);
                rOeil->FlushGraphRebuilds();

                NkRender3D *r3d = rOeil->GetRender3D();
                r3d->ResetFrame();
                if (auto *mc = rOeil->GetMaterialCollection()) {
                    mc->Upload();
                }

                NkCamera3DData cd;
                cd.position = vue.position;
                cd.target = cd.position + nkxr::NkXrForward(vue.orientation) * 5.f;
                cd.up = nkxr::NkXrUp(vue.orientation);
                cd.fovY = 70.f;
                cd.aspect = static_cast<float32>(eyeW) / static_cast<float32>(eyeH);
                cd.nearPlane = 0.05f;
                cd.farPlane = 100.f;

                NkSceneContext sctx;
                sctx.camera = NkCamera3D(cd);
                sctx.time = static_cast<float32>(img) / 60.f;

                NkLightDesc soleil;
                soleil.type = NkLightType::NK_DIRECTIONAL;
                soleil.direction = { -0.5f, -1.f, -0.35f };
                soleil.color = { 1.f, 0.96f, 0.88f };
                soleil.intensity = 3.f;
                soleil.castShadow = false;
                sctx.lights.PushBack(soleil);

                r3d->BeginScene(sctx);
                SoumettreSceneSimple(r3d, rOeil->GetMeshSystem());
                if (auto *graph = rOeil->GetRenderGraph()) {
                    graph->Execute(cmd);
                }
            };

            // Temps 2 : Rendu dans la cible prete par chaque chaine
            dessinerOeil(rGauche, ciblesGauche.cibles[idxG], views[0]);
            dessinerOeil(rDroit, ciblesDroite.cibles[idxD], views[1]);

            // Temps 3 : ReleaseImage avant la soumission
            chaineGauche->ReleaseImage();
            chaineDroite->ReleaseImage();

            const uint32 soumiseG = chaineGauche->GetLastReleasedIndex();
            const uint32 soumiseD = chaineDroite->GetLastReleasedIndex();

            if (auto *r2d = rEcran->GetRender2D()) {
                using TexHandleType = decltype(ciblesGauche.cibles[0]->GetColorResult());
                TexHandleType texG{};
                texG.id = static_cast<decltype(texG.id)>(chaineGauche->GetImageNative(soumiseG));
                TexHandleType texD{};
                texD.id = static_cast<decltype(texD.id)>(chaineDroite->GetImageNative(soumiseD));
                r2d->Begin(cmd, eyeW * 2, eyeH);
                r2d->DrawImage(texG, { 0.f, 0.f, static_cast<float32>(eyeW), static_cast<float32>(eyeH) });
                r2d->DrawImage(texD, { static_cast<float32>(eyeW), 0.f, static_cast<float32>(eyeW), static_cast<float32>(eyeH) });
                r2d->End();
            }

            rEcran->Present();
            rEcran->EndFrame();
        } else {
            chaineGauche->ReleaseImage();
            chaineDroite->ReleaseImage();
        }

        // Temps 4 : Soumission XR (EndFrame avec les deux chaines relachees)
        nkxr::NkXrLayerProjection layer;
        layer.views[0].swapchain = chaineGauche;
        layer.views[1].swapchain = chaineDroite;
        nkxr::NkXrFrameEndInfo endInfo;
        endInfo.displayTime = fs.predictedDisplayTime;
        endInfo.projection = &layer;
        session->EndFrame(endInfo);

        if (fTrace) {
            std::fprintf(fTrace, "image : %d, gauche : %u, droit : %u\n", img, idxG, idxD);
        }
    }

    if (fTrace) std::fclose(fTrace);
    if (fResize) std::fclose(fResize);

    session->RequestExit();
    session->End();
    DetruireOeil(session, rEcran, "oeil_gauche", chaineGauche, ciblesGauche, nullptr);
    DetruireOeil(session, rEcran, "oeil_droit", chaineDroite, ciblesDroite, nullptr);
    NkRenderer::Destroy(rDroit);
    NkRenderer::Destroy(rGauche);
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    nkxr::NkXrSession::Destroy(session);
    fenetre.Close();
    return 0;
}
