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

static void ConfigureAppData(NkAppData &d) { d.appName = "PanneauLisibleVR"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

uint64 LireEnvU64(const char *nom, uint64 defautVal) {
    const char *v = std::getenv(nom);
    if (!v || !*v) return defautVal;
    return static_cast<uint64>(std::strtoull(v, nullptr, 10));
}

float32 LireEnvF32(const char *nom, float32 defautVal) {
    const char *v = std::getenv(nom);
    if (!v || !*v) return defautVal;
    return static_cast<float32>(std::atof(v));
}

void Pave(NkRender3D *r3d, NkMeshSystem *meshes, const NkVec3f &centre,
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

// Police matricielle 5x7 compacte (majuscules, chiffres et ponctuation) pour
// dessiner des caracteres physiques 3D dont la hauteur reelle en metres vaut
// exactement hauteurLettre = distanceReference / 57.0f.
bool MotifGlyphe5x7(char c, uint8 lignes[7]) {
    if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    static const struct { char ch; uint8 r[7]; } kTable[] = {
        {'A', {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}},
        {'B', {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}},
        {'C', {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}},
        {'D', {0x1C,0x12,0x11,0x11,0x11,0x12,0x1C}},
        {'E', {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}},
        {'F', {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}},
        {'G', {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F}},
        {'H', {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}},
        {'I', {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}},
        {'K', {0x11,0x12,0x14,0x18,0x14,0x12,0x11}},
        {'L', {0x10,0x10,0x10,0x10,0x10,0x10,0x1F}},
        {'M', {0x11,0x1B,0x15,0x15,0x11,0x11,0x11}},
        {'N', {0x11,0x19,0x15,0x13,0x11,0x11,0x11}},
        {'O', {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}},
        {'P', {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}},
        {'R', {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}},
        {'S', {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}},
        {'T', {0x1F,0x04,0x04,0x04,0x04,0x04,0x04}},
        {'U', {0x11,0x11,0x11,0x11,0x11,0x11,0x0E}},
        {'V', {0x11,0x11,0x11,0x11,0x11,0x0A,0x04}},
        {'Z', {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}},
        {'0', {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}},
        {'1', {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}},
        {'2', {0x0E,0x11,0x01,0x06,0x08,0x10,0x1F}},
        {'4', {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}},
        {'5', {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}},
        {'7', {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}},
        {':', {0x00,0x04,0x04,0x00,0x04,0x04,0x00}},
        {'-', {0x00,0x00,0x00,0x1F,0x00,0x00,0x00}},
        {'.', {0x00,0x00,0x00,0x00,0x00,0x06,0x06}},
    };
    for (usize i = 0; i < sizeof(kTable) / sizeof(kTable[0]); ++i) {
        if (kTable[i].ch == c) {
            for (int r = 0; r < 7; ++r) lignes[r] = kTable[i].r[r];
            return true;
        }
    }
    return false;
}

void DessinerLigneTexteMonde(NkRender3D *r3d, NkMeshSystem *meshes,
                             const char *texte, const NkVec3f &centreLigne,
                             float32 hauteurLettreM, const NkVec3f &couleur) {
    const usize n = std::strlen(texte);
    if (n == 0) return;

    const float32 pasPixel = hauteurLettreM / 7.0f;
    const float32 largeurCar = 5.0f * pasPixel;
    const float32 avanceCar = 6.4f * pasPixel;
    const float32 largeurTotale = static_cast<float32>(n) * avanceCar - 1.4f * pasPixel;
    const float32 xDepart = centreLigne.x - largeurTotale * 0.5f;

    for (usize idx = 0; idx < n; ++idx) {
        if (texte[idx] == ' ') continue;
        uint8 motif[7]{};
        if (!MotifGlyphe5x7(texte[idx], motif)) continue;

        const float32 xCar = xDepart + static_cast<float32>(idx) * avanceCar;
        for (int lig = 0; lig < 7; ++lig) {
            // Fusion des pixels horizontaux adjacents d'une meme rangee
            int col = 0;
            while (col < 5) {
                if (((motif[lig] >> (4 - col)) & 1) == 0) {
                    ++col;
                    continue;
                }
                int debut = col;
                while (col < 5 && ((motif[lig] >> (4 - col)) & 1) != 0) {
                    ++col;
                }
                const int nbCols = col - debut;
                const float32 cx = xCar + (static_cast<float32>(debut) + 0.5f * static_cast<float32>(nbCols)) * pasPixel;
                const float32 cy = centreLigne.y + (3.0f - static_cast<float32>(lig)) * pasPixel;
                Pave(r3d, meshes,
                     { cx, cy, centreLigne.z },
                     { static_cast<float32>(nbCols) * pasPixel * 0.96f, pasPixel * 0.94f, 0.004f },
                     couleur, 0.25f);
            }
        }
    }
    (void)largeurCar;
}

void SoumettreSalleEtPanneau(NkRender3D *r3d, NkMeshSystem *meshes,
                             const NkVec3f &posPanneau, float32 hauteurLettreM) {
    // Salle 6 m x 6 m x 2.8 m avec dalles au sol pour percevoir la distance reelle
    Pave(r3d, meshes, { 0.f, -0.02f, 0.f }, { 6.0f, 0.04f, 6.0f }, { 0.36f, 0.35f, 0.33f }, 0.90f);
    Pave(r3d, meshes, { 0.f,  2.82f, 0.f }, { 6.0f, 0.04f, 6.0f }, { 0.78f, 0.78f, 0.76f }, 0.85f);
    Pave(r3d, meshes, { 0.f,  1.40f, -3.0f }, { 6.0f, 2.80f, 0.10f }, { 0.68f, 0.67f, 0.63f }, 0.80f);
    Pave(r3d, meshes, {-3.0f, 1.40f,  0.0f }, { 0.10f, 2.80f, 6.0f }, { 0.64f, 0.63f, 0.60f }, 0.80f);
    Pave(r3d, meshes, { 3.0f, 1.40f,  0.0f }, { 0.10f, 2.80f, 6.0f }, { 0.64f, 0.63f, 0.60f }, 0.80f);

    // Reperes de distance au sol tous les 75 cm devant le panneau
    for (int k = 1; k <= 4; ++k) {
        const float32 zMarque = posPanneau.z + 0.75f * static_cast<float32>(k);
        Pave(r3d, meshes, { 0.f, 0.003f, zMarque }, { 0.90f, 0.004f, 0.025f }, { 0.52f, 0.50f, 0.46f }, 0.8f);
    }

    // Pied et cadre du panneau ancre au MONDE (largeur 62 cm, hauteur 34 cm)
    Pave(r3d, meshes, { posPanneau.x, posPanneau.y * 0.5f, posPanneau.z - 0.02f },
         { 0.05f, posPanneau.y, 0.05f }, { 0.24f, 0.26f, 0.30f }, 0.5f);
    Pave(r3d, meshes, { posPanneau.x, 0.015f, posPanneau.z - 0.02f },
         { 0.34f, 0.03f, 0.24f }, { 0.22f, 0.24f, 0.28f }, 0.5f);

    // Fond sombre a fort contraste pour la lecture VR
    Pave(r3d, meshes, posPanneau, { 0.64f, 0.36f, 0.024f }, { 0.18f, 0.52f, 0.64f }, 0.35f);
    Pave(r3d, meshes, { posPanneau.x, posPanneau.y, posPanneau.z + 0.006f },
         { 0.60f, 0.32f, 0.018f }, { 0.07f, 0.09f, 0.13f }, 0.40f);

    // Texte concis (52 caracteres <= 100 caracteres max recommandes en VR)
    // Hauteur physique des lettres = hauteurLettreM (calculee via distanceRef / 57)
    const char *lignes[4] = {
        "SALLE VR 04",
        "CAPTEUR : OK",
        "CADENCE : 72 HZ",
        "MODE : CONFORT"
    };
    const float32 zTexte = posPanneau.z + 0.018f;
    const float32 interligne = hauteurLettreM * 2.15f;

    for (int i = 0; i < 4; ++i) {
        const float32 yLigne = posPanneau.y + (1.5f - static_cast<float32>(i)) * interligne;
        const NkVec3f coul = (i == 0) ? NkVec3f{ 0.35f, 0.95f, 0.82f } : NkVec3f{ 0.95f, 0.96f, 0.98f };
        DessinerLigneTexteMonde(r3d, meshes, lignes[i], { posPanneau.x, yLigne, zTexte }, hauteurLettreM, coul);
    }
}

} // namespace

int nkmain(const NkEntryState &) {
    // Densite angulaire equivalente Quest 2 (~21 pixels / degre) :
    // hauteur 960 px avec champ vertical 45.7 deg -> 960 / 45.7 = 21.0 px/deg.
    NkWindowConfig wcfg;
    wcfg.title = "Chapitre 14 - Exo 8 : Un panneau qu'on lit vraiment";
    wcfg.width = 960;
    wcfg.height = 960;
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

    // Calcul de la hauteur de lettre selon la regle du chapitre : distance / 57.
    // On fixe cette hauteur physique en millimetres pour la distance de reference
    // de 1.50 m (~26.3 mm), puis on observe le MEME panneau a 0.75 m, 1.50 m et 3.00 m.
    const float32 distanceReferenceM = 1.50f;
    const float32 hauteurLettreM = distanceReferenceM / 57.0f;

    const float32 distanceObservationM = LireEnvF32("PANNEAU_DISTANCE_M", 1.50f);
    const NkVec3f posPanneauMonde = { 0.0f, 1.70f, -1.50f };
    // Le simulateur NKXR place par defaut la tete a (0, 1.70, 0) et l'oeil gauche a x = -0.032 m :
    // un decalage de monde place l'observateur exactement a 0.75 m, 1.50 m ou 3.00 m du panneau
    // sans jamais ecrire dans la pose suivie.
    const NkVec3f decalageMonde = { 0.032f, 0.0f, posPanneauMonde.z + distanceObservationM };

    NkXrSessionDesc xrDesc;
    xrDesc.window = &fenetre;
    xrDesc.backend = NkXrBackendType::NK_XR_BACKEND_SIMULATOR;
    xrDesc.simulator.displayHz = 60.0f;

    NkXrSession *session = NkXrSession::Create(xrDesc);
    if (!session) return 1;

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
    od.name = "OeilGauche_Panneau";
    NkOffscreenTarget *cibleOeilGauche = rEcran->CreateOffscreen(od);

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
    cfgSalle.postProcess.fxaa = false; // aucun flou artificiel sur le seuil de 20 pixels
    NkRenderer *renderer = NkRenderer::Create(device, cfgSalle);
    if (!renderer) return 1;
    renderer->SetRenderSizeOverride(devInit.width, devInit.height);
    renderer->SetFinalColorTarget(rEcran->GetTextures()->GetRHIHandle(cibleOeilGauche->GetColorResult()));

    NkXrEvent xrEv{};
    while (session->PollEvent(xrEv)) {}
    session->Begin();

    const uint64 trameCapture = LireEnvU64("PANNEAU_SHOT", 0);
    const uint64 trameSortie = LireEnvU64("PANNEAU_EXIT", 0);
    const char *cheminCapture = std::getenv("PANNEAU_SHOT_PATH");
    if (!cheminCapture || !*cheminCapture) cheminCapture = "a-150cm.png";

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

        NkXrView vues[NK_XR_EYE_COUNT]{};
        session->LocateViews(NkXrSpace(NkXrSpaceType::NK_XR_SPACE_STAGE),
                             fs.predictedDisplayTime, vues);

        // Rendu et capture de l'OEIL GAUCHE SEUL (vues[0]), jamais du cote-a-cote
        if (rEcran->BeginFrame()) {
            NkICommandBuffer *cmd = rEcran->GetCmd();
            NkRender3D *r3d = renderer->GetRender3D();
            renderer->FlushGraphRebuilds();
            r3d->ResetFrame();
            if (auto *mc = renderer->GetMaterialCollection()) mc->Upload();

            const NkVec3f posOeilGauche = vues[0].position + decalageMonde;
            const NkVec3f avant = vues[0].orientation * NkVec3f(0.f, 0.f, -1.f);
            const NkVec3f haut  = vues[0].orientation * NkVec3f(0.f, 1.f,  0.f);

            NkCamera3DData cd;
            cd.position = posOeilGauche;
            cd.target = posOeilGauche + avant;
            cd.up = haut;
            cd.fovY = 45.7f; // 960 px / 45.7 deg = 21.0 pixels par degre (densite Quest 2)
            cd.aspect = static_cast<float32>(devInit.width) / static_cast<float32>(devInit.height);
            cd.nearPlane = 0.05f;
            cd.farPlane = 50.0f;

            NkSceneContext sctx;
            sctx.camera = NkCamera3D(cd);
            sctx.time = static_cast<float32>(trame) / 60.0f;
            r3d->SetIBLStrength(0.50f);

            NkLightDesc lumiere;
            lumiere.type = NkLightType::NK_DIRECTIONAL;
            lumiere.direction = { -0.25f, -0.85f, -0.45f };
            lumiere.color = { 1.0f, 0.98f, 0.95f };
            lumiere.intensity = 2.6f;
            lumiere.castShadow = false;
            sctx.lights.PushBack(lumiere);

            r3d->BeginScene(sctx);
            SoumettreSalleEtPanneau(r3d, renderer->GetMeshSystem(), posPanneauMonde, hauteurLettreM);
            if (auto *graph = renderer->GetRenderGraph()) graph->Execute(cmd);

            if (auto *r2d = rEcran->GetRender2D()) {
                r2d->Begin(cmd, devInit.width, devInit.height);
                r2d->DrawImage(cibleOeilGauche->GetColorResult(),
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
            cibleOeilGauche->Capture(cheminCapture);
        }
        if (trameSortie != 0 && trame >= trameSortie) {
            tourne = false;
        }
    }

    device->WaitIdle();
    session->RequestExit();
    while (session->PollEvent(xrEv)) {}
    session->End();
    rEcran->DestroyOffscreen(cibleOeilGauche);
    NkXrSession::Destroy(session);
    NkRenderer::Destroy(renderer);
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    fenetre.Close();
    return 0;
}
