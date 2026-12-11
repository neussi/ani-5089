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

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace nkentseu;
using namespace nkentseu::math;
using namespace nkentseu::renderer;
using namespace nkentseu::xr;

static void ConfigureAppData(NkAppData &d) { d.appName = "MaSalleConfort"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

enum class ModeDeplacement : uint8 {
    TELEPORTATION = 0,
    CONTINU = 1
};

enum class ModeRotation : uint8 {
    CRANS = 0,
    CONTINUE = 1
};

// Les quatre reglages de confort proposes AVANT la premiere experience,
// initialises aux valeurs par defaut prudentes du chapitre.
struct ReglagesConfort {
    ModeDeplacement deplacement = ModeDeplacement::TELEPORTATION;
    ModeRotation rotation = ModeRotation::CRANS;
    int32 angleCranDegres = 30; // 15, 30 ou 45 degres
    bool vignettage = true;     // fermeture progressive sur 0,25 s
};

float32 AxeZoneMorteRetiree(float32 valeur, float32 zoneMorte = 0.15f) noexcept {
    const float32 absVal = std::fabs(valeur);
    if (absVal < zoneMorte) return 0.0f;
    float32 t = (absVal - zoneMorte) / (1.0f - zoneMorte);
    if (t > 1.0f) t = 1.0f;
    return (valeur < 0.0f) ? -t : t;
}

// Garde une marge minimale de 45 cm devant les murs et la table pour eviter
// de se teleporter ou marcher le visage colle contre un obstacle.
NkVec3f BornerPositionConfort(NkVec3f pos) noexcept {
    pos.x = std::max(-1.55f, std::min(1.55f, pos.x));
    pos.z = std::max(-1.55f, std::min(1.55f, pos.z));
    return pos;
}

void Pave(NkRender3D *r3d, NkMeshSystem *meshes, const NkVec3f &centre,
          const NkVec3f &taille, const NkVec3f &teinte, float32 rugosite = 0.7f) {
    NkDrawCall3D dc;
    dc.mesh = meshes->GetCube();
    dc.transform = NkMat4f::Translate(centre) * NkMat4f::Scale(taille);
    dc.aabb = { centre - taille * 0.5f, centre + taille * 0.5f };
    dc.tint = teinte;
    dc.metallic = 0.f;
    dc.roughness = rugosite;
    r3d->Submit(dc);
}

void SoumettreSallePorteOuverte(NkRender3D *r3d, NkMeshSystem *meshes) {
    const float32 kPiece = 4.00f, kPlafond = 2.50f, kMur = 0.10f, kDemi = 2.00f;
    const NkVec3f grisMur = { 0.72f, 0.70f, 0.66f };
    const NkVec3f grisSol = { 0.40f, 0.38f, 0.35f };
    const NkVec3f bois = { 0.55f, 0.38f, 0.22f };

    Pave(r3d, meshes, { 0.f, -0.04f, 0.f }, { kPiece, 0.08f, kPiece }, grisSol, 0.9f);
    const float32 yMur = kPlafond * 0.5f, bord = kDemi + kMur * 0.5f;
    Pave(r3d, meshes, { 0.f, yMur, -bord }, { kPiece, kPlafond, kMur }, grisMur);
    Pave(r3d, meshes, { 0.f, yMur, bord }, { kPiece, kPlafond, kMur }, grisMur);
    Pave(r3d, meshes, { -bord, yMur, 0.f }, { kMur, kPlafond, kPiece }, grisMur);
    Pave(r3d, meshes, { bord, yMur, 0.f }, { kMur, kPlafond, kPiece }, grisMur);
    Pave(r3d, meshes, { 0.f, kPlafond + kMur * 0.5f, 0.f }, { kPiece, kMur, kPiece }, grisMur);

    // Porte entrouverte pivotee dans la piece ("La porte s'ouvre")
    Pave(r3d, meshes, { -0.35f, 1.00f, -1.58f }, { 0.05f, 2.00f, 0.88f }, bois, 0.55f);
    Pave(r3d, meshes, { 0.55f, 0.725f, -0.75f }, { 1.10f, 0.05f, 0.75f }, bois, 0.5f);
}

void AfficherMenuAvantExperience(const ReglagesConfort &r) {
    std::printf("\n=== REGLAGES DE CONFORT (AVANT L'ENTREE DANS LA SALLE) ===\n");
    std::printf(" [1] Deplacement     : %s\n",
                r.deplacement == ModeDeplacement::TELEPORTATION ? "TELEPORTATION (defaut)" : "CONTINU (2,5 m/s sans inertie)");
    std::printf(" [2] Rotation        : %s\n",
                r.rotation == ModeRotation::CRANS ? "CRANS ARMES (defaut)" : "CONTINUE");
    std::printf(" [3] Angle des crans : %d degres\n", static_cast<int>(r.angleCranDegres));
    std::printf(" [4] Vignettage      : %s\n", r.vignettage ? "ACTIF (fermeture douce 0,25 s)" : "DESACTIVE");
    std::printf(" [ENTREE] Commencer l'essai (arret libre a tout instant)\n");
    std::fflush(stdout);
}

} // namespace

int nkmain(const NkEntryState &state) {
    (void)state;

    ReglagesConfort reglages{};
    bool enEcranReglagesAvantEssai = true;
    AfficherMenuAvantExperience(reglages);

    NkWindowConfig cfg;
    cfg.title = "Ma salle - Reglages de confort avant l'essai";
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

    NkXrSessionDesc xrDesc{};
    xrDesc.backend = NkXrBackendType::NK_XR_BACKEND_SIMULATOR;
    xrDesc.window = &fenetre;
    xrDesc.simulator.eyeHeightMeters = 1.70f;
    xrDesc.simulator.displayHz = 72.0f;

    NkXrSession *session = NkXrSession::Create(xrDesc);
    if (!session) return 1;

    NkXrActionSet jeuActions;
    const NkXrActionHandle actDeplacer = jeuActions.CreateAction({
        "deplacer", NkXrActionType::NK_XR_ACTION_VEC2, NkXrActionUsage::NK_XR_USAGE_MOVE
    });
    const NkXrActionHandle actTourner = jeuActions.CreateAction({
        "tourner", NkXrActionType::NK_XR_ACTION_VEC2, NkXrActionUsage::NK_XR_USAGE_MOVE_RIGHT
    });
    const NkXrActionHandle actTeleporter = jeuActions.CreateAction({
        "teleporter", NkXrActionType::NK_XR_ACTION_BOOL, NkXrActionUsage::NK_XR_USAGE_SELECT
    });
    const NkXrActionHandle actPaumeDroite = jeuActions.CreateAction({
        "paume_droite", NkXrActionType::NK_XR_ACTION_POSE, NkXrActionUsage::NK_XR_USAGE_GRIP_POSE
    });
    session->AttachActionSet(jeuActions);

    NkRendererConfig cfgEcran = NkRendererConfig::For2D(device->GetApi(), devInit.width, devInit.height);
    cfgEcran.Enable(NK_SS_OFFSCREEN);
    NkRenderer *rEcran = NkRenderer::Create(device, cfgEcran);
    if (!rEcran || !rEcran->Initialize()) return 1;

    NkOffscreenDesc od;
    od.width = devInit.width;
    od.height = devInit.height;
    od.hasDepth = true;
    od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
    od.readable = true;
    od.readback = false;
    od.name = "MaSalle_Confort";
    NkOffscreenTarget *cible = rEcran->CreateOffscreen(od);

    NkRendererConfig cfgSalle = NkRendererConfig::ForGame(device->GetApi(), devInit.width, devInit.height);
    cfgSalle.Disable(NK_SS_RENDER2D);
    cfgSalle.Disable(NK_SS_TEXT);
    cfgSalle.Disable(NK_SS_OVERLAY);
    cfgSalle.Disable(NK_SS_VFX);
    cfgSalle.Enable(NK_SS_OFFSCREEN);
    NkRenderer *renderer = NkRenderer::Create(device, cfgSalle);
    if (!renderer || !renderer->Initialize()) return 1;
    NkPostConfig pp = renderer->GetConfig().postProcess;
    pp.ssao = false;
    renderer->SetPostConfig(pp);
    renderer->SetFinalColorTarget(rEcran->GetTextures()->GetRHIHandle(cible->GetColorResult()));

    NkXrEvent xrEv{};
    while (session->PollEvent(xrEv)) {
    }
    session->Begin();

    NkVec3f worldOffset = { 0.0f, 0.0f, 0.0f };
    float32 worldYawOffsetRad = 0.0f;
    bool rotationArmee = true;
    float32 intensiteVignettage = 0.0f;

    // Etat du fondu au noir court (80 ms avant et 80 ms apres) pour la teleportation
    bool teleportEnCours = false;
    float32 chronoFonduSec = 0.0f;
    bool sautEffectue = false;
    NkVec3f cibleSaut = { 0.0f, 0.0f, 0.0f };

    bool tourne = true;
    while (tourne && fenetre.IsOpen()) {
        NkEvent *ev = nullptr;
        while (NkEvents().PollEvent(ev)) {
            if (ev->As<NkWindowCloseEvent>() != nullptr) {
                tourne = false;
            }
            if (const auto *kp = ev->As<NkKeyPressEvent>()) {
                if (kp->GetKey() == NkKey::NK_ESCAPE) {
                    tourne = false;
                } else if (enEcranReglagesAvantEssai) {
                    if (kp->GetKey() == NkKey::NK_NUM1) {
                        reglages.deplacement = (reglages.deplacement == ModeDeplacement::TELEPORTATION)
                            ? ModeDeplacement::CONTINU : ModeDeplacement::TELEPORTATION;
                        AfficherMenuAvantExperience(reglages);
                    } else if (kp->GetKey() == NkKey::NK_NUM2) {
                        reglages.rotation = (reglages.rotation == ModeRotation::CRANS)
                            ? ModeRotation::CONTINUE : ModeRotation::CRANS;
                        AfficherMenuAvantExperience(reglages);
                    } else if (kp->GetKey() == NkKey::NK_NUM3) {
                        reglages.angleCranDegres = (reglages.angleCranDegres == 15) ? 30
                            : ((reglages.angleCranDegres == 30) ? 45 : 15);
                        AfficherMenuAvantExperience(reglages);
                    } else if (kp->GetKey() == NkKey::NK_NUM4) {
                        reglages.vignettage = !reglages.vignettage;
                        AfficherMenuAvantExperience(reglages);
                    } else if (kp->GetKey() == NkKey::NK_ENTER) {
                        enEcranReglagesAvantEssai = false;
                    }
                }
            }
        }
        if (!tourne) break;
        while (session->PollEvent(xrEv)) {
        }

        NkXrFrameState fs{};
        if (!session->WaitFrame(fs)) break;
        session->BeginFrame();
        session->SyncActions();

        float32 locoDt = static_cast<float32>(static_cast<double>(fs.predictedDisplayPeriod) * 1e-9);
        if (locoDt < 0.0f || locoDt > 0.25f) {
            locoDt = 1.0f / 72.0f;
        }

        NkXrView vues[NK_XR_EYE_COUNT]{};
        session->LocateViews(NkXrSpace(NkXrSpaceType::NK_XR_SPACE_STAGE),
                             fs.predictedDisplayTime, vues);

        NkXrPose posePaume{};
        const bool paumeOk = session->LocateActionPose(
            actPaumeDroite, NkXrSpace(NkXrSpaceType::NK_XR_SPACE_STAGE),
            fs.predictedDisplayTime, posePaume);

        bool enMouvementContinu = false;
        float32 opaciteFonduNoir = 0.0f;

        if (!enEcranReglagesAvantEssai) {
            NkXrActionStateVec2 etatMove{};
            NkXrActionStateVec2 etatTurn{};
            NkXrActionStateBool etatTp{};
            session->GetActionStateVec2(actDeplacer, etatMove);
            session->GetActionStateVec2(actTourner, etatTurn);
            session->GetActionStateBool(actTeleporter, etatTp);

            const NkQuatf rotMonde(NkMat4f::RotationY(NkAngle::FromRad(worldYawOffsetRad)));
            const NkQuatf orientMonde = (rotMonde * vues[0].orientation).Normalized();

            NkVec3f flatForward = orientMonde * NkVec3f(0.f, 0.f, -1.f);
            flatForward.y = 0.f;
            const float32 forwardLen = std::sqrt(flatForward.x * flatForward.x + flatForward.z * flatForward.z);

            // 1. Rotation (par crans avec armement ou continue) — avec verrouillage
            //    de la rotation continue pendant la marche (correction issue des essais !)
            const float32 axeTourner = etatTurn.active ? etatTurn.current.x : 0.0f;
            if (reglages.rotation == ModeRotation::CRANS) {
                if (std::fabs(axeTourner) < 0.50f) {
                    rotationArmee = true;
                } else if (rotationArmee) {
                    const float32 signe = (axeTourner < 0.0f) ? 1.0f : -1.0f;
                    worldYawOffsetRad += signe * (static_cast<float32>(reglages.angleCranDegres) * 3.14159265f / 180.0f);
                    rotationArmee = false;
                }
            } else {
                const float32 turnClean = AxeZoneMorteRetiree(axeTourner);
                if (std::fabs(turnClean) > 0.0f) {
                    worldYawOffsetRad -= turnClean * 1.40f * locoDt;
                    enMouvementContinu = true;
                }
            }

            // 2. Deplacement : teleportation avec fondu 80 ms sans changer l'orientation,
            //    ou marche continue a vitesse constante 2,5 m/s (bloquee si rotation continue en cours)
            if (reglages.deplacement == ModeDeplacement::TELEPORTATION) {
                if (!teleportEnCours && etatTp.active && etatTp.current && etatTp.changed && forwardLen > 1e-4f) {
                    const NkVec3f dir = flatForward * (1.f / forwardLen);
                    cibleSaut = BornerPositionConfort(worldOffset + dir * 1.10f);
                    teleportEnCours = true;
                    sautEffectue = false;
                    chronoFonduSec = 0.0f;
                }
                if (teleportEnCours) {
                    constexpr float32 kDemiFondu = 0.08f; // 80 ms avant + 80 ms apres
                    chronoFonduSec += locoDt;
                    if (!sautEffectue && chronoFonduSec >= kDemiFondu) {
                        // Saut instantane SANS toucher a worldYawOffsetRad (conservation d'orientation !)
                        worldOffset = cibleSaut;
                        sautEffectue = true;
                    }
                    if (chronoFonduSec < kDemiFondu) {
                        opaciteFonduNoir = chronoFonduSec / kDemiFondu;
                    } else if (chronoFonduSec < 2.0f * kDemiFondu) {
                        opaciteFonduNoir = 1.0f - (chronoFonduSec - kDemiFondu) / kDemiFondu;
                    } else {
                        opaciteFonduNoir = 0.0f;
                        teleportEnCours = false;
                    }
                }
            } else if (!enMouvementContinu && forwardLen > 1e-4f) {
                const float32 sx = etatMove.active ? AxeZoneMorteRetiree(etatMove.current.x) : 0.0f;
                const float32 sy = etatMove.active ? AxeZoneMorteRetiree(etatMove.current.y) : 0.0f;
                if (std::fabs(sx) > 0.0f || std::fabs(sy) > 0.0f) {
                    const NkVec3f dirAv = flatForward * (1.f / forwardLen);
                    const NkVec3f dirDr(-dirAv.z, 0.f, dirAv.x);
                    // Reduction automatique de 30 % sur le pas lateral pur (correction issue de la fiche 3)
                    worldOffset = BornerPositionConfort(
                        worldOffset + (dirAv * sy + dirDr * (sx * 0.70f)) * (2.5f * locoDt));
                    enMouvementContinu = true;
                }
            }
        }

        // 3. Vignettage progressif (fermeture/ouverture sur 0,25 s) — active d'office
        //    si le reglage vignettage est coche OU lors d'une rotation continue.
        const bool vignettageDemande = enMouvementContinu &&
            (reglages.vignettage || reglages.rotation == ModeRotation::CONTINUE);
        const float32 pasVig = locoDt / 0.25f;
        if (vignettageDemande) {
            intensiteVignettage = std::min(1.0f, intensiteVignettage + pasVig);
        } else {
            intensiteVignettage = std::max(0.0f, intensiteVignettage - pasVig);
        }

        // Application du decalage de monde complet (rotation + translation) a la camera ET aux mains
        const NkQuatf rotMonde(NkMat4f::RotationY(NkAngle::FromRad(worldYawOffsetRad)));
        const NkVec3f posCamMonde = (rotMonde * vues[0].position) + worldOffset;
        const NkQuatf oriCamMonde = (rotMonde * vues[0].orientation).Normalized();
        NkXrPose paumeMonde{};
        paumeMonde.position = (rotMonde * posePaume.position) + worldOffset;
        paumeMonde.orientation = (rotMonde * posePaume.orientation).Normalized();

        if (fs.shouldRender && rEcran->BeginFrame()) {
            NkICommandBuffer *cmd = rEcran->GetCmd();
            NkRender3D *r3d = renderer->GetRender3D();
            renderer->FlushGraphRebuilds();
            r3d->ResetFrame();
            if (auto *mc = renderer->GetMaterialCollection()) mc->Upload();

            NkCamera3DData cd;
            cd.position = posCamMonde;
            cd.target = posCamMonde + (oriCamMonde * NkVec3f(0.f, 0.f, -1.f));
            cd.up = oriCamMonde * NkVec3f(0.f, 1.f, 0.f);
            cd.fovY = 70.f;
            cd.aspect = static_cast<float32>(devInit.width) / static_cast<float32>(devInit.height);
            cd.nearPlane = 0.05f;
            cd.farPlane = 100.f;

            NkSceneContext sctx;
            sctx.camera = NkCamera3D(cd);
            r3d->SetIBLStrength(0.45f);

            NkLightDesc soleil;
            soleil.type = NkLightType::NK_DIRECTIONAL;
            soleil.direction = { -0.45f, -1.0f, -0.40f };
            soleil.color = { 1.f, 0.97f, 0.90f };
            soleil.intensity = 3.0f;
            soleil.castShadow = false;
            sctx.lights.PushBack(soleil);

            r3d->BeginScene(sctx);
            NkMeshSystem *meshes = renderer->GetMeshSystem();
            SoumettreSallePorteOuverte(r3d, meshes);
            if (paumeOk) {
                Pave(r3d, meshes, paumeMonde.position, { 0.10f, 0.04f, 0.12f }, { 0.18f, 0.54f, 0.88f }, 0.4f);
            }
            if (auto *graph = renderer->GetRenderGraph()) graph->Execute(cmd);

            const float32 wF = static_cast<float32>(devInit.width);
            const float32 hF = static_cast<float32>(devInit.height);
            if (auto *r2d = rEcran->GetRender2D()) {
                r2d->Begin(cmd, devInit.width, devInit.height);
                r2d->DrawImage(cible->GetColorResult(), { 0.f, 0.f, wF, hF });

                // Vignettage peripherique progressif pendant le mouvement
                if (intensiteVignettage > 0.001f) {
                    const float32 bordX = 170.0f * intensiteVignettage;
                    const float32 bordY = 105.0f * intensiteVignettage;
                    const NkVec4f noirVig = { 0.f, 0.f, 0.f, 0.82f * intensiteVignettage };
                    r2d->FillRect({ 0.f, 0.f, bordX, hF }, noirVig);
                    r2d->FillRect({ wF - bordX, 0.f, bordX, hF }, noirVig);
                    r2d->FillRect({ bordX, 0.f, wF - 2.f * bordX, bordY }, noirVig);
                    r2d->FillRect({ bordX, hF - bordY, wF - 2.f * bordX, bordY }, noirVig);
                }

                // Fondu au noir court (80 ms) de la teleportation
                if (opaciteFonduNoir > 0.001f) {
                    r2d->FillRect({ 0.f, 0.f, wF, hF }, { 0.f, 0.f, 0.f, opaciteFonduNoir });
                }

                // Panneau visuel des quatre reglages affiche AVANT la premiere experience
                if (enEcranReglagesAvantEssai) {
                    r2d->FillRect({ 260.f, 130.f, 760.f, 460.f }, { 0.06f, 0.08f, 0.12f, 0.92f });
                    const NkVec4f vertActif = { 0.18f, 0.80f, 0.42f, 1.0f };
                    const NkVec4f ambreAlt  = { 0.90f, 0.58f, 0.16f, 1.0f };
                    r2d->FillRect({ 310.f, 190.f, 660.f, 52.f },
                                  reglages.deplacement == ModeDeplacement::TELEPORTATION ? vertActif : ambreAlt);
                    r2d->FillRect({ 310.f, 265.f, 660.f, 52.f },
                                  reglages.rotation == ModeRotation::CRANS ? vertActif : ambreAlt);
                    r2d->FillRect({ 310.f, 340.f, static_cast<float32>(reglages.angleCranDegres * 14), 52.f }, vertActif);
                    r2d->FillRect({ 310.f, 415.f, 660.f, 52.f },
                                  reglages.vignettage ? vertActif : ambreAlt);
                }
                r2d->End();
            }
            rEcran->Present();
            rEcran->EndFrame();
        }

        NkXrFrameEndInfo endInfo{};
        endInfo.displayTime = fs.predictedDisplayTime;
        session->EndFrame(endInfo);
    }

    session->RequestExit();
    while (session->PollEvent(xrEv)) {
    }
    session->End();
    NkXrSession::Destroy(session);
    NkRenderer::Destroy(renderer);
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    fenetre.Close();
    return 0;
}
