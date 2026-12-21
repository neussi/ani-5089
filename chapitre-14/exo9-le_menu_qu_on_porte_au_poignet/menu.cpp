#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKEvent/NkKeyboardEvent.h"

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

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace nkentseu;
using namespace nkentseu::math;
using namespace nkentseu::renderer;
using namespace nkentseu::xr;

static void ConfigureAppData(NkAppData &d) { d.appName = "MenuPoignetVR"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

uint64 LireEnvU64(const char *nom, uint64 defautVal) {
    const char *v = std::getenv(nom);
    if (!v || !*v) return defautVal;
    return static_cast<uint64>(std::strtoull(v, nullptr, 10));
}

void PaveMonde(NkRender3D *r3d, NkMeshSystem *meshes, const NkVec3f &centre,
               const NkVec3f &taille, const NkVec3f &teinte, float32 rugosite = 0.70f) {
    NkDrawCall3D dc;
    dc.mesh = meshes->GetCube();
    dc.transform = NkMat4f::Translate(centre) * NkMat4f::Scale(taille);
    dc.aabb = { centre - taille * 0.5f, centre + taille * 0.5f };
    dc.tint = teinte;
    dc.metallic = 0.0f;
    dc.roughness = rugosite;
    dc.castShadow = false;
    r3d->Submit(dc);
}

void PaveDansPose(NkRender3D *r3d, NkMeshSystem *meshes, const NkXrPose &base,
                  const NkVec3f &posLocale, const NkVec3f &taille,
                  const NkVec3f &teinte, float32 rugosite = 0.40f) {
    NkXrPose local;
    local.position = posLocale;
    const NkXrPose monde = base * local;

    NkDrawCall3D dc;
    dc.mesh = meshes->GetCube();
    dc.transform = monde.ToMat4() * NkMat4f::Scale(taille);
    const NkVec3f r = { 0.45f, 0.45f, 0.45f };
    dc.aabb = { monde.position - r, monde.position + r };
    dc.tint = teinte;
    dc.metallic = 0.04f;
    dc.roughness = rugosite;
    dc.castShadow = false;
    r3d->Submit(dc);
}

bool MotifGlyphe5x7(char c, uint8 lignes[7]) {
    if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    static const struct { char ch; uint8 r[7]; } kTable[] = {
        {'A', {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}},
        {'C', {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}},
        {'E', {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}},
        {'G', {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F}},
        {'I', {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}},
        {'L', {0x10,0x10,0x10,0x10,0x10,0x10,0x1F}},
        {'M', {0x11,0x1B,0x15,0x15,0x11,0x11,0x11}},
        {'N', {0x11,0x19,0x15,0x13,0x11,0x11,0x11}},
        {'O', {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}},
        {'R', {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}},
        {'S', {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}},
        {'T', {0x1F,0x04,0x04,0x04,0x04,0x04,0x04}},
        {'U', {0x11,0x11,0x11,0x11,0x11,0x11,0x0E}},
    };
    for (usize i = 0; i < sizeof(kTable) / sizeof(kTable[0]); ++i) {
        if (kTable[i].ch == c) {
            for (int r = 0; r < 7; ++r) lignes[r] = kTable[i].r[r];
            return true;
        }
    }
    return false;
}

void DessinerTexteSurPose(NkRender3D *r3d, NkMeshSystem *meshes, const NkXrPose &posePanneau,
                          const char *texte, const NkVec3f &centreLocal,
                          float32 hauteurLettreM, const NkVec3f &couleur) {
    const usize n = std::strlen(texte);
    if (n == 0) return;

    const float32 pas = hauteurLettreM / 7.0f;
    const float32 avance = 6.4f * pas;
    const float32 largTot = static_cast<float32>(n) * avance - 1.4f * pas;
    const float32 x0 = centreLocal.x - largTot * 0.5f;

    for (usize idx = 0; idx < n; ++idx) {
        if (texte[idx] == ' ') continue;
        uint8 motif[7]{};
        if (!MotifGlyphe5x7(texte[idx], motif)) continue;

        const float32 xCar = x0 + static_cast<float32>(idx) * avance;
        for (int lig = 0; lig < 7; ++lig) {
            int col = 0;
            while (col < 5) {
                if (((motif[lig] >> (4 - col)) & 1) == 0) {
                    ++col;
                    continue;
                }
                int deb = col;
                while (col < 5 && ((motif[lig] >> (4 - col)) & 1) != 0) {
                    ++col;
                }
                const int nb = col - deb;
                const float32 lx = xCar + (static_cast<float32>(deb) + 0.5f * static_cast<float32>(nb)) * pas;
                const float32 ly = centreLocal.y + (3.0f - static_cast<float32>(lig)) * pas;
                PaveDansPose(r3d, meshes, posePanneau,
                             { lx, ly, centreLocal.z },
                             { static_cast<float32>(nb) * pas * 0.96f, pas * 0.94f, 0.003f },
                             couleur, 0.25f);
            }
        }
    }
}

void SoumettreDecorSalle(NkRender3D *r3d, NkMeshSystem *meshes) {
    PaveMonde(r3d, meshes, { 0.f, -0.02f, 0.f }, { 5.0f, 0.04f, 5.0f }, { 0.35f, 0.34f, 0.32f }, 0.90f);
    PaveMonde(r3d, meshes, { 0.f,  2.62f, 0.f }, { 5.0f, 0.04f, 5.0f }, { 0.78f, 0.78f, 0.76f }, 0.85f);
    PaveMonde(r3d, meshes, { 0.f,  1.30f, -2.5f }, { 5.0f, 2.60f, 0.10f }, { 0.68f, 0.67f, 0.63f }, 0.80f);
    PaveMonde(r3d, meshes, {-2.5f, 1.30f,  0.0f }, { 0.10f, 2.60f, 5.0f }, { 0.63f, 0.62f, 0.59f }, 0.80f);
    PaveMonde(r3d, meshes, { 2.5f, 1.30f,  0.0f }, { 0.10f, 2.60f, 5.0f }, { 0.63f, 0.62f, 0.59f }, 0.80f);
    // Table au fond de la piece pour ancrer visuellement l'espace
    PaveMonde(r3d, meshes, { 0.f,  0.74f, -1.55f }, { 1.20f, 0.05f, 0.75f }, { 0.55f, 0.39f, 0.24f }, 0.65f);
    PaveMonde(r3d, meshes, {-0.52f, 0.36f, -1.25f }, { 0.06f, 0.72f, 0.06f }, { 0.42f, 0.29f, 0.18f }, 0.70f);
    PaveMonde(r3d, meshes, { 0.52f, 0.36f, -1.25f }, { 0.06f, 0.72f, 0.06f }, { 0.42f, 0.29f, 0.18f }, 0.70f);
}

void DessinerMainGaucheAvecMontre(NkRender3D *r3d, NkMeshSystem *meshes, const NkXrPose &paumeGauche) {
    // Paume gauche + avant-bras + bracelet de montre indiquant clairement la rotation du poignet
    PaveDansPose(r3d, meshes, paumeGauche, { 0.00f, 0.00f, 0.00f }, { 0.095f, 0.032f, 0.115f }, { 0.22f, 0.56f, 0.86f }, 0.45f);
    PaveDansPose(r3d, meshes, paumeGauche, { 0.058f, 0.005f, -0.015f }, { 0.028f, 0.026f, 0.055f }, { 0.22f, 0.56f, 0.86f }, 0.45f);
    PaveDansPose(r3d, meshes, paumeGauche, { 0.00f, -0.004f, 0.135f }, { 0.072f, 0.046f, 0.165f }, { 0.15f, 0.38f, 0.64f }, 0.50f);
    // Bracelet sombre et cadran sur la face interne (+Y de la paume)
    PaveDansPose(r3d, meshes, paumeGauche, { 0.00f, 0.002f, 0.075f }, { 0.082f, 0.054f, 0.030f }, { 0.12f, 0.14f, 0.18f }, 0.35f);
    PaveDansPose(r3d, meshes, paumeGauche, { 0.00f, 0.031f, 0.075f }, { 0.044f, 0.008f, 0.026f }, { 0.20f, 0.88f, 0.72f }, 0.25f);
}

} // namespace

int nkmain(const NkEntryState &) {
    NkWindowConfig wcfg;
    wcfg.title = "Chapitre 14 - Exo 9 : Le menu qu'on porte au poignet";
    wcfg.width = 960;
    wcfg.height = 720;
    wcfg.centered = true;

    NkWindow fenetre(wcfg);
    if (!fenetre.IsValid()) return 1;

    NkDeviceInitInfo devInit;
    devInit.surface = fenetre.GetSurfaceDesc();
    devInit.width = wcfg.width;
    devInit.height = wcfg.height;

    NkIDevice *device = NkDeviceFactory::CreateForApi(NkGraphicsApi::NK_GFX_API_OPENGL, devInit);
    if (!device || !device->IsValid()) {
        device = NkDeviceFactory::CreateAutoDetect(devInit);
    }
    if (!device || !device->IsValid()) return 1;

    NkXrSessionDesc xrDesc;
    xrDesc.window = &fenetre;
    xrDesc.backend = NkXrBackendType::NK_XR_BACKEND_SIMULATOR;
    xrDesc.simulator.poseFixed = true;
    xrDesc.simulator.position = { 0.0f, 1.65f, 1.10f };
    xrDesc.simulator.yawDegrees = 0.0f;
    xrDesc.simulator.pitchDegrees = -14.0f;
    xrDesc.simulator.displayHz = 60.0f;

    NkXrSession *session = NkXrSession::Create(xrDesc);
    if (!session) return 1;

    // Declaration des actions XR :
    // - Paume GAUCHE (NK_XR_USAGE_GRIP_POSE_LEFT) : support physique du menu au poignet ;
    // - Visee DROITE (NK_XR_USAGE_AIM_POSE)       : rayon de pointage (jamais GRIP_POSE !) ;
    // - Haptique DROITE (NK_XR_USAGE_HAPTIC)      : impulsion tres courte a l'entree sur un bouton.
    NkXrActionSet actions;
    const NkXrActionHandle actPaumeGauche = actions.CreateAction({
        "paume_gauche",
        NkXrActionType::NK_XR_ACTION_POSE,
        NkXrActionUsage::NK_XR_USAGE_GRIP_POSE_LEFT
    });
    const NkXrActionHandle actViseeDroite = actions.CreateAction({
        "visee_droite",
        NkXrActionType::NK_XR_ACTION_POSE,
        NkXrActionUsage::NK_XR_USAGE_AIM_POSE
    });
    const NkXrActionHandle actSelection = actions.CreateAction({
        "selectionner",
        NkXrActionType::NK_XR_ACTION_BOOL,
        NkXrActionUsage::NK_XR_USAGE_SELECT
    });
    const NkXrActionHandle actHaptiqueDroite = actions.CreateAction({
        "vibrer_droite",
        NkXrActionType::NK_XR_ACTION_HAPTIC,
        NkXrActionUsage::NK_XR_USAGE_HAPTIC
    });
    session->AttachActionSet(actions);

    NkRendererConfig cfgEcran = NkRendererConfig::For2D(device->GetApi(), devInit.width, devInit.height);
    cfgEcran.Enable(NK_SS_OFFSCREEN);
    NkRenderer *rEcran = NkRenderer::Create(device, cfgEcran);
    if (!rEcran) return 1;

    NkOffscreenDesc od;
    od.width = devInit.width;
    od.height = devInit.height;
    od.hasDepth = true;
    od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
    od.readable = true;
    od.readback = true;
    od.name = "OeilGauche_MenuPoignet";
    NkOffscreenTarget *cibleOeil = rEcran->CreateOffscreen(od);

    NkRendererConfig cfgSalle = NkRendererConfig::ForGame(device->GetApi(), devInit.width, devInit.height);
    cfgSalle.Disable(NK_SS_RENDER2D);
    cfgSalle.Disable(NK_SS_TEXT);
    cfgSalle.Disable(NK_SS_OVERLAY);
    cfgSalle.Disable(NK_SS_VFX);
    cfgSalle.Disable(NK_SS_ANIMATION);
    cfgSalle.Enable(NK_SS_OFFSCREEN);
    cfgSalle.postProcess.ssao = false;
    cfgSalle.postProcess.bloom = false;
    cfgSalle.postProcess.taa = false;
    cfgSalle.postProcess.fxaa = true;
    NkRenderer *renderer = NkRenderer::Create(device, cfgSalle);
    if (!renderer) return 1;
    renderer->SetRenderSizeOverride(devInit.width, devInit.height);
    renderer->SetFinalColorTarget(rEcran->GetTextures()->GetRHIHandle(cibleOeil->GetColorResult()));

    bool poignetTourneVersVisage = (LireEnvU64("POIGNET_OUVERT", 1) != 0);
    NkEvents().AddEventCallback<NkKeyPressEvent>([&](NkKeyPressEvent *e) {
        if (e->GetKey() == NkKey::NK_R) {
            poignetTourneVersVisage = !poignetTourneVersVisage;
        }
    });

    NkXrEvent xrEv{};
    while (session->PollEvent(xrEv)) {}
    session->Begin();

    const uint64 trameCapture = LireEnvU64("MENU_SHOT", 0);
    const uint64 trameSortie = LireEnvU64("MENU_EXIT", 0);
    const char *cheminCapture = std::getenv("MENU_SHOT_PATH");
    if (!cheminCapture || !*cheminCapture) {
        cheminCapture = poignetTourneVersVisage ? "ouvert.png" : "range.png";
    }

    // Seuil du produit scalaire entre la normale de la paume gauche et la direction vers le regard
    const float32 kSeuilProduitScalaire = 0.65f;
    int32 boutonSurvolePrecedent = -1;
    uint64 trame = 0;
    bool tourne = true;

    while (tourne && fenetre.IsOpen()) {
        NkEvent *ev = nullptr;
        while (NkEvents().PollEvent(ev)) {
            if (ev->As<NkWindowCloseEvent>() != nullptr) tourne = false;
        }
        if (!tourne) break;
        while (session->PollEvent(xrEv)) {}

        NkXrFrameState fs{};
        if (!session->WaitFrame(fs)) break;
        session->BeginFrame();
        session->SyncActions();

        NkXrView vues[NK_XR_EYE_COUNT]{};
        session->LocateViews(NkXrSpace(NkXrSpaceType::NK_XR_SPACE_STAGE),
                             fs.predictedDisplayTime, vues);

        NkXrPose paumeGauche{};
        NkXrPose viseeDroite{};
        session->LocateActionPose(actPaumeGauche, NkXrSpace(NkXrSpaceType::NK_XR_SPACE_STAGE),
                                  fs.predictedDisplayTime, paumeGauche);
        session->LocateActionPose(actViseeDroite, NkXrSpace(NkXrSpaceType::NK_XR_SPACE_STAGE),
                                  fs.predictedDisplayTime, viseeDroite);

        NkXrActionStateBool etatClic{};
        session->GetActionStateBool(actSelection, etatClic);

        // En simulation bureau sans manettes 6DoF, on applique la posture du poignet
        // gauche (tourne vers le visage vs poignet baisse) et l'orientation de visee droite.
        NkXrPose posturePoignetSim;
        if (poignetTourneVersVisage) {
            posturePoignetSim.position = { 0.03f, 0.11f, -0.30f };
            posturePoignetSim.orientation =
                NkQuatf(NkAngle::FromDeg(76.0f), { 1.f, 0.f, 0.f }) *
                NkQuatf(NkAngle::FromDeg(14.0f), { 0.f, 0.f, -1.f });
        } else {
            posturePoignetSim.position = { -0.02f, -0.02f, -0.26f };
            posturePoignetSim.orientation =
                NkQuatf(NkAngle::FromDeg(-22.0f), { 0.f, 0.f, 1.f });
        }
        paumeGauche = paumeGauche * posturePoignetSim;

        // 1) Produit scalaire entre la normale sortante de la paume (+Y local) et
        //    l'oppose de la direction du regard (vecteur allant vers le visage).
        const NkVec3f normalePaume = (paumeGauche.orientation * NkVec3f(0.f, 1.f, 0.f)).Normalized();
        const NkVec3f directionRegard = (vues[0].orientation * NkVec3f(0.f, 0.f, -1.f)).Normalized();
        const float32 produitScalaire = normalePaume.Dot(directionRegard * -1.0f);
        const bool menuOuvert = (produitScalaire > kSeuilProduitScalaire);

        // 2) Composition de poses : le menu flotte legerement au-dessus de la paume gauche,
        //    sa face +Z locale alignee sur la normale +Y de la paume.
        NkXrPose decalageMenuSurPaume;
        decalageMenuSurPaume.position = { 0.0f, 0.13f, -0.02f };
        decalageMenuSurPaume.orientation = NkQuatf(NkAngle::FromDeg(-90.0f), { 1.f, 0.f, 0.f });
        const NkXrPose poseMenu = paumeGauche * decalageMenuSurPaume;

        // Orientation de visee droite (en simulation bureau, pointe naturellement vers le bouton central GRILLE)
        viseeDroite.position = viseeDroite.position + NkVec3f{ 0.03f, 0.02f, 0.06f };
        const NkVec3f cibleSim = menuOuvert
            ? (poseMenu.position + poseMenu.orientation * NkVec3f{ 0.02f, -0.012f, 0.0f })
            : (vues[0].position + NkVec3f{ -0.10f, -0.30f, -1.10f });
        const NkVec3f versCible = (cibleSim - viseeDroite.position).Normalized();
        const float32 yawVisee = std::atan2(-versCible.x, -versCible.z);
        const float32 pitchVisee = std::asin(NkClamp(versCible.y, -1.0f, 1.0f));
        viseeDroite.orientation =
            NkQuatf(NkAngle::FromRad(yawVisee), { 0.f, 1.f, 0.f }) *
            NkQuatf(NkAngle::FromRad(pitchVisee), { 1.f, 0.f, 0.f });

        // 3) Pointage par lancer de rayon depuis la POSE DE VISEE droite (AIM_POSE)
        const NkVec3f origRayon = viseeDroite.position;
        const NkVec3f dirRayon = (viseeDroite.orientation * NkVec3f(0.f, 0.f, -1.f)).Normalized();
        float32 longueurRayon = 0.75f;
        int32 boutonSurvole = -1;
        NkVec3f pointImpactMonde = origRayon + dirRayon * longueurRayon;

        // Grandes cibles adaptees a un bras tendu qui tremble (22 cm x 5.2 cm a ~55 cm -> > 5 degres !)
        const float32 kDemiLargMenu = 0.135f;
        const float32 kDemiHautMenu = 0.110f;
        const float32 kDemiLargBouton = 0.110f;
        const float32 kDemiHautBouton = 0.026f;
        const float32 yBoutons[3] = { 0.048f, -0.012f, -0.072f };

        if (menuOuvert) {
            const NkVec3f normalePlan = (poseMenu.orientation * NkVec3f(0.f, 0.f, 1.f)).Normalized();
            const float32 denom = dirRayon.Dot(normalePlan);
            if (std::fabs(denom) > 1e-4f) {
                const float32 tHit = (poseMenu.position - origRayon).Dot(normalePlan) / denom;
                if (tHit > 0.02f && tHit < 1.80f) {
                    const NkVec3f pHit = origRayon + dirRayon * tHit;
                    const NkVec3f pLocal = poseMenu.orientation.Conjugate() * (pHit - poseMenu.position);
                    if (std::fabs(pLocal.x) <= kDemiLargMenu && std::fabs(pLocal.y) <= kDemiHautMenu) {
                        longueurRayon = tHit;
                        pointImpactMonde = pHit;
                        for (int32 b = 0; b < 3; ++b) {
                            if (std::fabs(pLocal.x) <= kDemiLargBouton &&
                                std::fabs(pLocal.y - yBoutons[b]) <= kDemiHautBouton) {
                                boutonSurvole = b;
                                break;
                            }
                        }
                    }
                }
            }
        }

        // Vibration haptique tres courte a l'entree du rayon sur un bouton (front de survol)
        if (boutonSurvole >= 0 && boutonSurvole != boutonSurvolePrecedent) {
            session->ApplyHaptic(actHaptiqueDroite, 0.35f, 0.06f);
        }
        boutonSurvolePrecedent = boutonSurvole;

        if (rEcran->BeginFrame()) {
            NkICommandBuffer *cmd = rEcran->GetCmd();
            NkRender3D *r3d = renderer->GetRender3D();
            NkMeshSystem *meshes = renderer->GetMeshSystem();
            renderer->FlushGraphRebuilds();
            r3d->ResetFrame();
            if (auto *mc = renderer->GetMaterialCollection()) mc->Upload();

            NkCamera3DData cd;
            cd.position = vues[0].position;
            cd.target = vues[0].position + directionRegard;
            cd.up = vues[0].orientation * NkVec3f(0.f, 1.f, 0.f);
            cd.fovY = 64.0f;
            cd.aspect = static_cast<float32>(devInit.width) / static_cast<float32>(devInit.height);
            cd.nearPlane = 0.04f;
            cd.farPlane = 50.0f;

            NkSceneContext sctx;
            sctx.camera = NkCamera3D(cd);
            sctx.time = static_cast<float32>(trame) / 60.0f;
            r3d->SetIBLStrength(0.48f);

            NkLightDesc soleil;
            soleil.type = NkLightType::NK_DIRECTIONAL;
            soleil.direction = { -0.35f, -0.90f, -0.35f };
            soleil.color = { 1.0f, 0.98f, 0.94f };
            soleil.intensity = 2.6f;
            soleil.castShadow = false;
            sctx.lights.PushBack(soleil);

            r3d->BeginScene(sctx);
            SoumettreDecorSalle(r3d, meshes);

            // Main gauche et bracelet-montre
            DessinerMainGaucheAvecMontre(r3d, meshes, paumeGauche);

            // Menu attache a la paume gauche : dessine UNIQUEMENT si produitScalaire > seuil
            if (menuOuvert) {
                PaveDansPose(r3d, meshes, poseMenu, { 0.f, 0.f, -0.006f },
                             { kDemiLargMenu * 2.04f, kDemiHautMenu * 2.04f, 0.010f },
                             { 0.18f, 0.72f, 0.84f }, 0.30f);
                PaveDansPose(r3d, meshes, poseMenu, { 0.f, 0.f, 0.000f },
                             { kDemiLargMenu * 1.94f, kDemiHautMenu * 1.94f, 0.010f },
                             { 0.07f, 0.10f, 0.15f }, 0.40f);

                // Hauteur de lettre calculee pour ~0.60 m de bras : 0.80 / 57 = 14 mm
                const float32 hTitre = 0.72f / 57.0f;
                const float32 hBouton = 0.82f / 57.0f;
                DessinerTexteSurPose(r3d, meshes, poseMenu, "MENU", { 0.f, 0.088f, 0.008f },
                                     hTitre, { 0.35f, 0.95f, 0.85f });

                const char *nomsBoutons[3] = { "RECENTRER", "GRILLE", "SON" };
                for (int32 b = 0; b < 3; ++b) {
                    const bool survole = (boutonSurvole == b);
                    const NkVec3f coulFond = survole
                        ? (etatClic.current ? NkVec3f{ 0.95f, 0.55f, 0.15f } : NkVec3f{ 0.16f, 0.76f, 0.46f })
                        : NkVec3f{ 0.16f, 0.23f, 0.33f };
                    PaveDansPose(r3d, meshes, poseMenu, { 0.f, yBoutons[b], 0.006f },
                                 { kDemiLargBouton * 2.0f, kDemiHautBouton * 2.0f, 0.008f },
                                 coulFond, 0.32f);
                    DessinerTexteSurPose(r3d, meshes, poseMenu, nomsBoutons[b],
                                         { 0.f, yBoutons[b], 0.012f }, hBouton,
                                         { 0.97f, 0.98f, 1.00f });
                }
            }

            // Manette droite + rayon visible partant de la POSE DE VISEE (AIM_POSE)
            PaveDansPose(r3d, meshes, viseeDroite, { 0.f, -0.01f, 0.05f },
                         { 0.044f, 0.040f, 0.135f }, { 0.20f, 0.24f, 0.30f }, 0.40f);
            PaveDansPose(r3d, meshes, viseeDroite, { 0.f, 0.f, -longueurRayon * 0.5f },
                         { 0.005f, 0.005f, longueurRayon },
                         (boutonSurvole >= 0) ? NkVec3f{ 0.25f, 1.00f, 0.58f } : NkVec3f{ 0.22f, 0.88f, 1.00f },
                         0.20f);

            if (menuOuvert && longueurRayon < 0.74f) {
                NkDrawCall3D curseur;
                curseur.mesh = meshes->GetSphere();
                curseur.transform = NkMat4f::Translate(pointImpactMonde) *
                                    NkMat4f::Scale({ 0.016f, 0.016f, 0.016f });
                curseur.aabb = { pointImpactMonde - NkVec3f{0.03f, 0.03f, 0.03f},
                                 pointImpactMonde + NkVec3f{0.03f, 0.03f, 0.03f} };
                curseur.tint = { 1.0f, 0.95f, 0.30f };
                curseur.roughness = 0.2f;
                curseur.castShadow = false;
                r3d->Submit(curseur);
            }

            if (auto *graph = renderer->GetRenderGraph()) graph->Execute(cmd);

            if (auto *r2d = rEcran->GetRender2D()) {
                r2d->Begin(cmd, devInit.width, devInit.height);
                r2d->DrawImage(cibleOeil->GetColorResult(),
                               { 0.f, 0.f, static_cast<float32>(devInit.width), static_cast<float32>(devInit.height) });
                r2d->End();
            }
            rEcran->Present();
            rEcran->EndFrame();
        }

        NkXrFrameEndInfo endInfo{};
        endInfo.displayTime = fs.predictedDisplayTime;
        session->EndFrame(endInfo);

        ++trame;
        if (trameCapture != 0 && trame == trameCapture) {
            device->WaitIdle();
            cibleOeil->Capture(cheminCapture);
        }
        if (trameSortie != 0 && trame >= trameSortie) {
            tourne = false;
        }
    }

    device->WaitIdle();
    session->RequestExit();
    while (session->PollEvent(xrEv)) {}
    session->End();
    rEcran->DestroyOffscreen(cibleOeil);
    NkXrSession::Destroy(session);
    NkRenderer::Destroy(renderer);
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    fenetre.Close();
    return 0;
}
