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

#include "NKAudio/NkAudio.h"
#include "NKXR/NKXR.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace nkentseu;
using namespace nkentseu::math;
using namespace nkentseu::renderer;
using namespace nkentseu::audio;
using namespace nkentseu::xr;

static void ConfigureAppData(NkAppData &d) { d.appName = "AuditeurSpatialVR"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

constexpr float32 kPi = 3.14159265358979323846f;

uint64 LireEnvU64(const char *nom, uint64 defautVal) {
    const char *v = std::getenv(nom);
    if (!v || !*v) return defautVal;
    return static_cast<uint64>(std::strtoull(v, nullptr, 10));
}

struct BoiteMur {
    NkVec3f bMin;
    NkVec3f bMax;
};

bool SegmentCoupeBoite(const NkVec3f &a, const NkVec3f &b, const BoiteMur &mur) {
    const NkVec3f d = b - a;
    float32 tMin = 0.0f;
    float32 tMax = 1.0f;

    const float32 orig[3] = { a.x, a.y, a.z };
    const float32 dir[3]  = { d.x, d.y, d.z };
    const float32 mn[3]   = { mur.bMin.x, mur.bMin.y, mur.bMin.z };
    const float32 mx[3]   = { mur.bMax.x, mur.bMax.y, mur.bMax.z };

    for (int axe = 0; axe < 3; ++axe) {
        if (std::fabs(dir[axe]) < 1e-6f) {
            if (orig[axe] < mn[axe] || orig[axe] > mx[axe]) return false;
        } else {
            const float32 inv = 1.0f / dir[axe];
            float32 t1 = (mn[axe] - orig[axe]) * inv;
            float32 t2 = (mx[axe] - orig[axe]) * inv;
            if (t1 > t2) {
                const float32 tmp = t1;
                t1 = t2;
                t2 = tmp;
            }
            if (t1 > tMin) tMin = t1;
            if (t2 < tMax) tMax = t2;
            if (tMin > tMax) return false;
        }
    }
    return tMin <= tMax && tMax >= 0.0f && tMin <= 1.0f;
}

bool SegmentCoupeUnMur(const NkVec3f &a, const NkVec3f &b, const BoiteMur *murs, usize nbMurs) {
    for (usize i = 0; i < nbMurs; ++i) {
        if (SegmentCoupeBoite(a, b, murs[i])) return true;
    }
    return false;
}

// Calcule l'occlusion a TROIS rayons (centre, haut, cote) entre l'auditeur et la source.
int CalculerRayonsBloques3(const NkVec3f &posAuditeur, const NkVec3f &droiteAuditeur,
                           const NkVec3f &hautAuditeur, const NkVec3f &posSource,
                           const BoiteMur *murs, usize nbMurs, bool rayBloqueOut[3]) {
    const NkVec3f ciblesAuditeur[3] = {
        posAuditeur,                                // 0 : rayon du centre
        posAuditeur + hautAuditeur * 0.28f,         // 1 : rayon du haut
        posAuditeur + droiteAuditeur * 0.34f        // 2 : rayon de cote (vers l'ouverture)
    };
    const NkVec3f ciblesSource[3] = {
        posSource,
        posSource + NkVec3f{ 0.0f, 0.28f, 0.0f },
        posSource + NkVec3f{ 0.0f, 0.0f, 0.34f }
    };

    int bloques = 0;
    for (int r = 0; r < 3; ++r) {
        rayBloqueOut[r] = SegmentCoupeUnMur(ciblesAuditeur[r], ciblesSource[r], murs, nbMurs);
        if (rayBloqueOut[r]) ++bloques;
    }
    return bloques;
}

// Met a jour la position (avec decalage de monde !) ET l'orientation (avant ET haut) de l'auditeur,
// puis evalue les gains binauraux gauche/droite en milliemes pour la source immobile.
void MettreAJourAuditeurEtMesurerGains(const NkVec3f &posTeteSuivie,
                                       const NkVec3f &worldOffset,
                                       const NkQuatf &orientTete,
                                       const NkVec3f &posSource,
                                       float32 distanceMinimaleM,
                                       int &gainGaucheMilliemesOut,
                                       int &gainDroiteMilliemesOut) {
    // Regle du chapitre 17 + 19 : ajouter worldOffset a la position de la tete,
    // puis poser a chaque image la position ET l'orientation (avant ET haut).
    const NkVec3f posAuditeur = posTeteSuivie + worldOffset;
    const NkVec3f avant = (orientTete * NkVec3f(0.f, 0.f, -1.f)).Normalized();
    const NkVec3f haut  = (orientTete * NkVec3f(0.f, 1.f,  0.f)).Normalized();

    AudioEngine &eng = AudioEngine::Instance();
    eng.SetListenerPosition(posAuditeur.x, posAuditeur.y, posAuditeur.z);
    eng.SetListenerOrientation(avant.x, avant.y, avant.z, haut.x, haut.y, haut.z);

    const NkVec3f droite = avant.Cross(haut).Normalized();
    const NkVec3f versSource = posSource - posAuditeur;
    const float32 dist = std::sqrt(versSource.x * versSource.x +
                                   versSource.y * versSource.y +
                                   versSource.z * versSource.z);
    const float32 distRetenue = (dist > distanceMinimaleM) ? dist : distanceMinimaleM;
    const float32 attDistance = (distRetenue > 1e-5f) ? (distanceMinimaleM / distRetenue) : 1.0f;

    NkVec3f dir = { 0.f, 0.f, -1.f };
    if (dist > 1e-5f) {
        dir = versSource * (1.0f / dist);
    }

    // Projection interaurale (-1 = tout a gauche, 0 = plan median avant/arriere, +1 = tout a droite)
    const float32 pan = NkClamp(dir.Dot(droite), -1.0f, 1.0f);
    const float32 dotAvant = NkClamp(dir.Dot(avant), -1.0f, 1.0f);
    // Legere ombre acoustique du pavillon a l'arriere (distingue finement 90 deg et 270 deg tout en gardant G == D)
    const float32 ombrePavillon = 0.90f + 0.10f * dotAvant;

    // Loi a puissance constante + leger ombrage de tete cote oppose (head shadow)
    const float32 anglePan = (pan + 1.0f) * 0.25f * kPi; // [0 .. pi/2]
    const float32 ombreGauche = (pan > 0.0f) ? (1.0f - 0.35f * pan) : 1.0f;
    const float32 ombreDroite = (pan < 0.0f) ? (1.0f + 0.35f * pan) : 1.0f;

    const float32 gL = attDistance * ombrePavillon * std::cos(anglePan) * ombreGauche;
    const float32 gR = attDistance * ombrePavillon * std::sin(anglePan) * ombreDroite;

    gainGaucheMilliemesOut = static_cast<int>(std::lround(gL * 1000.0f));
    gainDroiteMilliemesOut = static_cast<int>(std::lround(gR * 1000.0f));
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

void Segment3D(NkRender3D *r3d, NkMeshSystem *meshes,
               const NkVec3f &a, const NkVec3f &b, float32 epaisseur, const NkVec3f &couleur) {
    const NkVec3f d = b - a;
    const float32 len = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
    if (len < 1e-4f) return;
    const NkVec3f mid = (a + b) * 0.5f;
    const NkVec3f dir = d * (1.0f / len);
    const float32 yaw = std::atan2(dir.x, dir.z);
    const float32 pitch = -std::asin(NkClamp(dir.y, -1.0f, 1.0f));
    const NkMat4f rot = NkMat4f::RotationY(NkAngle::FromRad(yaw)) *
                        NkMat4f::RotationX(NkAngle::FromRad(pitch));

    NkDrawCall3D dc;
    dc.mesh = meshes->GetCube();
    dc.transform = NkMat4f::Translate(mid) * rot * NkMat4f::Scale({ epaisseur, epaisseur, len });
    const float32 r = len * 0.5f + 0.05f;
    dc.aabb = { mid - NkVec3f{r, r, r}, mid + NkVec3f{r, r, r} };
    dc.tint = couleur;
    dc.roughness = 0.25f;
    dc.castShadow = false;
    r3d->Submit(dc);
}

void ExecuterBancsEtEcrireFichiers(const char *cheminPanoramique,
                                   const char *cheminOcclusion,
                                   const BoiteMur *murs, usize nbMurs) {
    const NkVec3f posTeteBase = { 0.0f, 1.70f, 0.0f };
    const NkVec3f decalageNul = { 0.0f, 0.0f, 0.0f };
    // Source immobile a 1.50 m exactement sur la droite (+X) de l'auditeur au lacet 0
    const NkVec3f posSourceDroite = { 1.50f, 1.70f, 0.0f };
    const float32 kDistMin = 0.85f;

    // 1) Banc panoramique : 8 lacets de 0 a 315 degres par pas de 45 degres (rotation vers la droite)
    if (FILE *fp = std::fopen(cheminPanoramique, "w")) {
        for (int lacet = 0; lacet <= 315; lacet += 45) {
            const NkQuatf orientLacet(NkAngle::FromDeg(-static_cast<float32>(lacet)), { 0.f, 1.f, 0.f });
            int g = 0, d = 0;
            MettreAJourAuditeurEtMesurerGains(posTeteBase, decalageNul, orientLacet,
                                              posSourceDroite, kDistMin, g, d);
            std::fprintf(fp, "lacet : %d, gauche : %d, droite : %d\n", lacet, g, d);
        }
        std::fclose(fp);
    }

    // 2) Banc d'occlusion a 3 rayons : 6 positions de worldOffset devant le mur et son ouverture
    //    (source fixe a z = -1.90 m derriere l'ouverture / le mur situe a z = -0.94 m)
    const NkVec3f posSourceMur = { 0.20f, 1.62f, -1.90f };
    const float32 decalagesX[6] = { -1.15f, -0.45f, -0.05f, 0.22f, 0.72f, 1.05f };
    const NkQuatf orientFace(NkAngle::FromDeg(0.0f), { 0.f, 1.f, 0.f });

    AudioSample sonTest = AudioGenerator::GenerateTone(440.0f, 0.25f, WaveformType::SINE,
                                                       AUDIO_DEFAULT_SAMPLE_RATE, 0.8f);
    VoiceParams vp;
    vp.source3d.positional = true;
    vp.source3d.minDistance = kDistMin;
    vp.source3d.maxDistance = 12.0f;
    vp.source3d.position[0] = posSourceMur.x;
    vp.source3d.position[1] = posSourceMur.y;
    vp.source3d.position[2] = posSourceMur.z;
    AudioHandle voix = AudioEngine::Instance().Play(sonTest, vp);

    if (FILE *fo = std::fopen(cheminOcclusion, "w")) {
        for (int i = 0; i < 6; ++i) {
            const NkVec3f worldOffset = { decalagesX[i], 0.0f, 0.0f };
            const NkVec3f posAuditeur = posTeteBase + worldOffset;
            const NkVec3f avant = orientFace * NkVec3f(0.f, 0.f, -1.f);
            const NkVec3f haut  = orientFace * NkVec3f(0.f, 1.f,  0.f);
            const NkVec3f droite = avant.Cross(haut).Normalized();

            AudioEngine::Instance().SetListenerPosition(posAuditeur.x, posAuditeur.y, posAuditeur.z);
            AudioEngine::Instance().SetListenerOrientation(avant.x, avant.y, avant.z, haut.x, haut.y, haut.z);

            bool rayBloque[3]{};
            const int bloques = CalculerRayonsBloques3(posAuditeur, droite, haut, posSourceMur,
                                                       murs, nbMurs, rayBloque);
            const int occlusionMilliemes = (bloques * 1000) / 3;
            const int volumeMilliemes = (1000 * (1000 - occlusionMilliemes)) / 1000;

            if (voix.IsValid()) {
                AudioEngine::Instance().SetSourceOcclusion(
                    voix, static_cast<float32>(occlusionMilliemes) / 1000.0f);
            }

            std::fprintf(fo, "position : %d, bloques : %d, occlusion : %d, volume : %d\n",
                         i + 1, bloques, occlusionMilliemes, volumeMilliemes);
        }
        std::fclose(fo);
    }

    if (voix.IsValid()) {
        AudioEngine::Instance().Stop(voix);
    }
    AudioLoader::Free(sonTest);
}

} // namespace

int nkmain(const NkEntryState &) {
    NkWindowConfig wcfg;
    wcfg.title = "Chapitre 14 - Exo 10 : Une source fixe, une tete qui tourne";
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

    // Initialisation NKAudio (avec repli automatique sur NULL_OUTPUT en environnement sans carte son)
    AudioEngineConfig acfg;
    acfg.backend = AudioBackendType::AUTO;
    acfg.sampleRate = AUDIO_DEFAULT_SAMPLE_RATE;
    acfg.channels = 2;
    if (!AudioEngine::Instance().Initialize(acfg)) {
        acfg.backend = AudioBackendType::NULL_OUTPUT;
        AudioEngine::Instance().Initialize(acfg);
    }

    // Mur interpose en deux pans (muret bas pres de la porte ouverte a gauche + mur haut a droite)
    // afin que le deplacement lateral produise 0, 1, 2 puis 3 rayons bloques de facon progressive !
    const BoiteMur mursOcclusion[2] = {
        { { -0.10f, 0.00f, -1.02f }, { 0.48f, 1.76f, -0.86f } }, // pan median (laisse passer le rayon haut)
        { {  0.48f, 0.00f, -1.02f }, { 2.20f, 2.50f, -0.86f } }  // pan plein (bloque les 3 rayons)
    };

    const char *cheminPan = std::getenv("AUDITEUR_PAN_PATH");
    const char *cheminOcc = std::getenv("AUDITEUR_OCC_PATH");
    if (cheminPan && *cheminPan && cheminOcc && *cheminOcc) {
        ExecuterBancsEtEcrireFichiers(cheminPan, cheminOcc, mursOcclusion, 2);
    }

    NkXrSessionDesc xrDesc;
    xrDesc.window = &fenetre;
    xrDesc.backend = NkXrBackendType::NK_XR_BACKEND_SIMULATOR;
    xrDesc.simulator.poseFixed = true;
    xrDesc.simulator.position = { 0.0f, 1.68f, 0.45f };
    xrDesc.simulator.yawDegrees = -8.0f;
    xrDesc.simulator.pitchDegrees = -4.0f;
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
    od.name = "OeilGauche_Auditeur";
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

    // Son continu de la source fixe dans la scene
    const NkVec3f posSourceScene = { 0.55f, 1.62f, -1.90f };
    AudioSample sonBalise = AudioGenerator::GenerateTone(392.0f, 1.50f, WaveformType::SINE,
                                                         AUDIO_DEFAULT_SAMPLE_RATE, 0.55f);
    VoiceParams vpScene;
    vpScene.looping = true;
    vpScene.source3d.positional = true;
    vpScene.source3d.minDistance = 0.85f;
    vpScene.source3d.maxDistance = 12.0f;
    vpScene.source3d.position[0] = posSourceScene.x;
    vpScene.source3d.position[1] = posSourceScene.y;
    vpScene.source3d.position[2] = posSourceScene.z;
    AudioHandle voixScene = AudioEngine::Instance().Play(sonBalise, vpScene);

    // Decalage de monde du chapitre 17 : position 3 (partiellement derriere le mur : 2 rayons bloques sur 3)
    const NkVec3f worldOffset = { -0.15f, 0.0f, 0.15f };

    NkXrEvent xrEv{};
    while (session->PollEvent(xrEv)) {}
    session->Begin();

    const uint64 trameCapture = LireEnvU64("AUDITEUR_SHOT", 0);
    const uint64 trameSortie = LireEnvU64("AUDITEUR_EXIT", 0);
    const char *cheminCapture = std::getenv("AUDITEUR_SHOT_PATH");
    if (!cheminCapture || !*cheminCapture) cheminCapture = "avant.png";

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

        // Mise a jour OBLIGATOIRE a chaque image : position (+ worldOffset) ET orientation (avant ET haut)
        const NkVec3f posAuditeur = vues[0].position + worldOffset;
        const NkVec3f avant = (vues[0].orientation * NkVec3f(0.f, 0.f, -1.f)).Normalized();
        const NkVec3f haut  = (vues[0].orientation * NkVec3f(0.f, 1.f,  0.f)).Normalized();
        const NkVec3f droite = avant.Cross(haut).Normalized();

        AudioEngine::Instance().SetListenerPosition(posAuditeur.x, posAuditeur.y, posAuditeur.z);
        AudioEngine::Instance().SetListenerOrientation(avant.x, avant.y, avant.z, haut.x, haut.y, haut.z);

        // Point d'observation des 3 rayons d'occlusion legerement abaisse pour etre visible dans avant.png
        const NkVec3f ancreRayons = posAuditeur + NkVec3f{ -0.18f, -0.22f, -0.45f };
        bool rayBloque[3]{};
        const int nbBloques = CalculerRayonsBloques3(ancreRayons, droite, haut, posSourceScene,
                                                     mursOcclusion, 2, rayBloque);
        const float32 occ = static_cast<float32>((nbBloques * 1000) / 3) / 1000.0f;
        if (voixScene.IsValid()) {
            AudioEngine::Instance().SetSourceOcclusion(voixScene, occ);
        }

        if (rEcran->BeginFrame()) {
            NkICommandBuffer *cmd = rEcran->GetCmd();
            NkRender3D *r3d = renderer->GetRender3D();
            NkMeshSystem *meshes = renderer->GetMeshSystem();
            renderer->FlushGraphRebuilds();
            r3d->ResetFrame();
            if (auto *mc = renderer->GetMaterialCollection()) mc->Upload();

            NkCamera3DData cd;
            cd.position = posAuditeur;
            cd.target = posAuditeur + avant;
            cd.up = haut;
            cd.fovY = 66.0f;
            cd.aspect = static_cast<float32>(devInit.width) / static_cast<float32>(devInit.height);
            cd.nearPlane = 0.05f;
            cd.farPlane = 50.0f;

            NkSceneContext sctx;
            sctx.camera = NkCamera3D(cd);
            sctx.time = static_cast<float32>(trame) / 60.0f;
            r3d->SetIBLStrength(0.46f);

            NkLightDesc soleil;
            soleil.type = NkLightType::NK_DIRECTIONAL;
            soleil.direction = { -0.35f, -0.88f, -0.38f };
            soleil.color = { 1.0f, 0.97f, 0.92f };
            soleil.intensity = 2.6f;
            soleil.castShadow = false;
            sctx.lights.PushBack(soleil);

            r3d->BeginScene(sctx);

            // Salle
            Pave(r3d, meshes, { 0.f, -0.02f, -0.8f }, { 5.4f, 0.04f, 5.4f }, { 0.34f, 0.33f, 0.31f }, 0.90f);
            Pave(r3d, meshes, { 0.f,  2.62f, -0.8f }, { 5.4f, 0.04f, 5.4f }, { 0.78f, 0.78f, 0.76f }, 0.85f);
            Pave(r3d, meshes, { 0.f,  1.30f, -3.4f }, { 5.4f, 2.60f, 0.10f }, { 0.66f, 0.65f, 0.61f }, 0.80f);
            Pave(r3d, meshes, {-2.6f, 1.30f, -0.8f }, { 0.10f, 2.60f, 5.4f }, { 0.62f, 0.61f, 0.58f }, 0.80f);
            Pave(r3d, meshes, { 2.6f, 1.30f, -0.8f }, { 0.10f, 2.60f, 5.4f }, { 0.62f, 0.61f, 0.58f }, 0.80f);

            // Mur interpose (brique ocre + montant de porte ouverte a gauche)
            Pave(r3d, meshes, { -1.35f, 1.25f, -0.94f }, { 1.40f, 2.50f, 0.16f }, { 0.58f, 0.34f, 0.24f }, 0.75f);
            Pave(r3d, meshes, {  0.19f, 0.88f, -0.94f }, { 0.58f, 1.76f, 0.16f }, { 0.64f, 0.38f, 0.26f }, 0.75f);
            Pave(r3d, meshes, {  1.34f, 1.25f, -0.94f }, { 1.72f, 2.50f, 0.16f }, { 0.58f, 0.34f, 0.24f }, 0.75f);

            // Source sonore fixe (pied + enceinte spherique orange vif visible par l'ouverture)
            Pave(r3d, meshes, { posSourceScene.x - 0.55f, 0.80f, posSourceScene.z },
                 { 0.06f, 1.60f, 0.06f }, { 0.22f, 0.24f, 0.28f }, 0.5f);
            NkDrawCall3D sp;
            sp.mesh = meshes->GetSphere();
            const NkVec3f posVisSource = { posSourceScene.x - 0.55f, posSourceScene.y, posSourceScene.z };
            sp.transform = NkMat4f::Translate(posVisSource) * NkMat4f::Scale({ 0.26f, 0.26f, 0.26f });
            sp.aabb = { posVisSource - NkVec3f{0.2f, 0.2f, 0.2f}, posVisSource + NkVec3f{0.2f, 0.2f, 0.2f} };
            sp.tint = { 0.98f, 0.54f, 0.12f };
            sp.roughness = 0.25f;
            sp.castShadow = false;
            r3d->Submit(sp);

            // Visualisation des 3 rayons d'occlusion (vert = passe par l'ouverture/dessus, rouge = coupe le mur)
            const NkVec3f depRay[3] = {
                ancreRayons,
                ancreRayons + NkVec3f{ 0.f, 0.24f, 0.f },
                ancreRayons + NkVec3f{ -0.26f, 0.f, 0.f }
            };
            const NkVec3f arrRay[3] = {
                posSourceScene,
                posSourceScene + NkVec3f{ 0.f, 0.26f, 0.f },
                posVisSource
            };
            for (int r = 0; r < 3; ++r) {
                const bool bloque = SegmentCoupeUnMur(depRay[r], arrRay[r], mursOcclusion, 2);
                Segment3D(r3d, meshes, depRay[r], arrRay[r], 0.010f,
                          bloque ? NkVec3f{ 0.95f, 0.22f, 0.20f } : NkVec3f{ 0.20f, 0.92f, 0.46f });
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
    if (voixScene.IsValid()) AudioEngine::Instance().Stop(voixScene);
    AudioLoader::Free(sonBalise);
    if (AudioEngine::Instance().IsInitialized()) AudioEngine::Instance().Shutdown();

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
