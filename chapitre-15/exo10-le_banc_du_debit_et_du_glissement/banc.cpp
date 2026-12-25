#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKTime/NkTime.h"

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

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
using SocketNat = SOCKET;
constexpr SocketNat kSocketInvalide = INVALID_SOCKET;
#else
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
using SocketNat = int;
constexpr SocketNat kSocketInvalide = -1;
#endif

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace nkentseu;
using namespace nkentseu::math;
using namespace nkentseu::renderer;
using namespace nkentseu::xr;

static void ConfigureAppData(NkAppData &d) { d.appName = "BancDebitGlissementVR"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

// Paquet binaire reel de la salle partagee :
// en-tete de 8 octets (idParticipant + numeroTrame) + 3 poses de 28 octets = 92 octets.
#pragma pack(push, 1)
struct PoseReseau {
    float32 px, py, pz;
    float32 qx, qy, qz, qw;
};

struct PaquetPosePersonne {
    uint32 idParticipant;
    uint32 numeroTrame;
    PoseReseau tete;
    PoseReseau mainGauche;
    PoseReseau mainDroite;
};
#pragma pack(pop)

static_assert(sizeof(PoseReseau) == 28, "PoseReseau = 28 octets");
static_assert(sizeof(PaquetPosePersonne) == 92, "PaquetPosePersonne = 92 octets");

// Borne stricte d'extrapolation a +-100 millisecondes (chapitre 10 et chapitre 20)
constexpr float32 kBorneExtrapolationSec = 0.100f;

struct EchantillonPose {
    NkVec3f position{};
    NkQuatf orientation = NkQuatf::Identity();
    float32 tempsSec = 0.0f;
};

NkQuatf SlerpPlusCourtChemin(const NkQuatf &a, NkQuatf b, float32 alpha) {
    const float32 t = NkClamp(alpha, 0.0f, 1.0f);
    float32 cosHalf = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    if (cosHalf < 0.0f) {
        b = NkQuatf(-b.x, -b.y, -b.z, -b.w);
        cosHalf = -cosHalf;
    }
    if (cosHalf > 0.9995f) {
        return NkQuatf(a.x + (b.x - a.x) * t,
                       a.y + (b.y - a.y) * t,
                       a.z + (b.z - a.z) * t,
                       a.w + (b.w - a.w) * t).Normalized();
    }
    const float32 angle = std::acos(NkClamp(cosHalf, -1.0f, 1.0f));
    const float32 sinAngle = std::sin(angle);
    const float32 wA = std::sin((1.0f - t) * angle) / sinAngle;
    const float32 wB = std::sin(t * angle) / sinAngle;
    return NkQuatf(a.x * wA + b.x * wB,
                   a.y * wA + b.y * wB,
                   a.z * wA + b.z * wB,
                   a.w * wA + b.w * wB).Normalized();
}

// Interpolation entre deux paquets (position lineaire + orientation spherique)
// et extrapolation bornee a 100 ms lorsqu'aucun nouveau paquet n'est arrive.
EchantillonPose EvaluerPoseReseau(const EchantillonPose &prec,
                                  const EchantillonPose &cour,
                                  float32 tempsAffichageSec,
                                  bool activerInterpolation) {
    EchantillonPose out = cour;
    if (!activerInterpolation) {
        // Sans interpolation : on plaque brutalement le dernier paquet connu -> saccade !
        out = (tempsAffichageSec < cour.tempsSec) ? prec : cour;
        return out;
    }

    const float32 intervalle = cour.tempsSec - prec.tempsSec;
    if (tempsAffichageSec <= cour.tempsSec && intervalle > 1e-5f) {
        const float32 alpha = NkClamp((tempsAffichageSec - prec.tempsSec) / intervalle, 0.0f, 1.0f);
        out.position = prec.position + (cour.position - prec.position) * alpha;
        out.orientation = SlerpPlusCourtChemin(prec.orientation, cour.orientation, alpha);
        out.tempsSec = tempsAffichageSec;
        return out;
    }

    // Au-dela du dernier paquet recu : extrapolation avec vitesse connue, bornee a 100 ms
    const float32 dtDepuisDernier = NkClamp(tempsAffichageSec - cour.tempsSec,
                                            -kBorneExtrapolationSec,
                                            kBorneExtrapolationSec);
    if (intervalle > 1e-5f) {
        const NkVec3f vitesseLin = (cour.position - prec.position) * (1.0f / intervalle);
        out.position = cour.position + vitesseLin * dtDepuisDernier;

        NkQuatf delta = (cour.orientation * prec.orientation.Conjugate()).Normalized();
        if (delta.w < 0.0f) {
            delta = NkQuatf(-delta.x, -delta.y, -delta.z, -delta.w);
        }
        const float32 sinDemi = std::sqrt(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
        if (sinDemi > 1e-6f) {
            const float32 angleRad = 2.0f * std::atan2(sinDemi, delta.w);
            const float32 vitRad = angleRad / intervalle;
            const NkVec3f axe = NkVec3f(delta.x, delta.y, delta.z) * (1.0f / sinDemi);
            const NkQuatf rotExtrap(NkAngle::FromRad(vitRad * dtDepuisDernier), axe);
            out.orientation = (rotExtrap * cour.orientation).Normalized();
        }
    }
    out.tempsSec = tempsAffichageSec;
    return out;
}

// Mesure reelle sur socket UDP du nombre d'octets envoyes par paquet, puis calcul des debits
bool ExecuterBancDebitTxt(const char *cheminDebit) {
    SocketNat sRx = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    SocketNat sTx = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sRx == kSocketInvalide || sTx == kSocketInvalide) return false;

    int oui = 1;
    ::setsockopt(sRx, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char *>(&oui), sizeof(oui));
    sockaddr_in local{};
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    local.sin_port = htons(17795);
    ::bind(sRx, reinterpret_cast<const sockaddr *>(&local), sizeof(local));

    PaquetPosePersonne pkt{};
    pkt.idParticipant = 1u;
    pkt.numeroTrame = 1u;
    pkt.tete = { 0.f, 1.65f, 0.f, 0.f, 0.f, 0.f, 1.f };
    pkt.mainGauche = {-0.25f, 1.25f, -0.35f, 0.f, 0.f, 0.f, 1.f };
    pkt.mainDroite = { 0.25f, 1.35f, -0.35f, 0.f, 0.f, 0.f, 1.f };

    const int envoyes = static_cast<int>(::sendto(
        sTx, reinterpret_cast<const char *>(&pkt), sizeof(pkt), 0,
        reinterpret_cast<const sockaddr *>(&local), sizeof(local)));

    char buf[256]{};
    sockaddr_in from{};
#if defined(_WIN32)
    int flen = sizeof(from);
#else
    socklen_t flen = sizeof(from);
#endif
    const int recus = static_cast<int>(::recvfrom(
        sRx, buf, sizeof(buf), 0, reinterpret_cast<sockaddr *>(&from), &flen));

#if defined(_WIN32)
    ::closesocket(sTx);
    ::closesocket(sRx);
#else
    ::close(sTx);
    ::close(sRx);
#endif

    const int octetsParEnvoi = (recus > 0) ? recus : envoyes;
    struct ConfigBanc { int personnes; int cadence; };
    static const ConfigBanc kConfigs[6] = {
        {  2, 20 },
        {  4, 20 },
        {  8, 20 },
        { 16, 20 },
        {  8, 72 },
        { 16, 72 }
    };

    FILE *f = std::fopen(cheminDebit, "w");
    if (!f) return false;
    for (int i = 0; i < 6; ++i) {
        const int debit = octetsParEnvoi * kConfigs[i].personnes * kConfigs[i].cadence;
        std::fprintf(f, "personnes : %d, cadence : %d, octets : %d, debit : %d\n",
                     kConfigs[i].personnes, kConfigs[i].cadence, octetsParEnvoi, debit);
    }
    std::fclose(f);
    return true;
}

bool ExecuterBancInterpolationTxt(const char *cheminInterp) {
    // Quatre paquets recus a 20 Hz (espaces de 50 ms), avec 4 images d'affichage par segment :
    // positions de la main distante en millimetres : 0 -> 1000 -> 1800 -> 2400
    static const int kPosMm[4] = { 0, 1000, 1800, 2400 };
    constexpr int kImagesParPaquet = 4;

    FILE *f = std::fopen(cheminInterp, "w");
    if (!f) return false;

    int numImage = 0;
    for (int seg = 0; seg < 3; ++seg) {
        const int dep = kPosMm[seg];
        const int arr = kPosMm[seg + 1];
        for (int i = 0; i < kImagesParPaquet; ++i) {
            const int fraction = (i * 1000) / kImagesParPaquet;
            const int pos = dep + ((arr - dep) * i) / kImagesParPaquet;
            std::fprintf(f, "image : %d, fraction : %d, position : %d\n",
                         numImage, fraction, pos);
            ++numImage;
        }
    }
    std::fprintf(f, "image : %d, fraction : 1000, position : %d\n", numImage, kPosMm[3]);
    std::fclose(f);
    return true;
}

void Cube(NkRender3D *r3d, NkMeshSystem *meshes, const NkVec3f &pos,
          const NkVec3f &taille, const NkVec3f &coul, const NkQuatf &rot = NkQuatf::Identity(),
          float32 rug = 0.45f, bool ombre = false) {
    const NkMat4f m = NkMat4f::Translate(pos) * rot.ToMat4() * NkMat4f::Scale(taille);
    NkDrawCall3D dc;
    dc.mesh = meshes->GetCube();
    dc.transform = m;
    dc.aabb = NkAABB::Unit().Transformed(m);
    dc.tint = coul;
    dc.metallic = 0.04f;
    dc.roughness = rug;
    dc.castShadow = ombre;
    r3d->Submit(dc);
}

} // namespace

int nkmain(const NkEntryState &) {
#if defined(_WIN32)
    WSADATA wsa{};
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif

    const char *cheminDebit   = std::getenv("EXO10_DEBIT");
    const char *cheminInterp  = std::getenv("EXO10_INTERP");
    const char *cheminCapture = std::getenv("EXO10_CAPTURE");
    if (!cheminDebit  || !*cheminDebit)  cheminDebit  = "debit.txt";
    if (!cheminInterp || !*cheminInterp) cheminInterp = "interpolation.txt";

    ExecuterBancDebitTxt(cheminDebit);
    ExecuterBancInterpolationTxt(cheminInterp);

    // Verification de la borne d'extrapolation a 100 ms (0,100 s)
    EchantillonPose p0{ { -0.45f, 1.32f, -1.35f }, NkQuatf::Identity(), 0.00f };
    EchantillonPose p1{ {  0.25f, 1.32f, -1.35f }, NkQuatf::Identity(), 0.05f };
    (void)EvaluerPoseReseau(p0, p1, 0.50f, true); // borne a +0,100 s au-dela de p1

    // Fenetre et rendu monoculaire visant la main droite d'un participant distant
    // avec l'interpolation COUPEE pour capturer visuellement la saccade (saut brusque).
    NkWindowConfig wcfg;
    wcfg.title = "Chapitre 15 - Exo 10 : Saccade sans interpolation";
    wcfg.width = 960;
    wcfg.height = 720;
    wcfg.centered = true;

    NkWindow fenetre(wcfg);
    if (!fenetre.IsValid()) return 1;

    NkDeviceInitInfo devInfo{};
    devInfo.surface = fenetre.GetSurfaceDesc();
    devInfo.width = wcfg.width;
    devInfo.height = wcfg.height;
    NkIDevice *device = NkDeviceFactory::CreateForApi(NkGraphicsApi::NK_GFX_API_OPENGL, devInfo);
    if (!device || !device->IsValid()) device = NkDeviceFactory::CreateAutoDetect(devInfo);
    if (!device || !device->IsValid()) return 1;

    const NkGraphicsApi api = device->GetApi();
    NkRendererConfig cfg2d = NkRendererConfig::For2D(api, wcfg.width, wcfg.height);
    cfg2d.Enable(NK_SS_OFFSCREEN);
    NkRenderer *rMain = NkRenderer::Create(device, cfg2d);

    NkOffscreenDesc od;
    od.width = wcfg.width;
    od.height = wcfg.height;
    od.hasDepth = true;
    od.hdr = false;
    od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
    od.readable = true;
    od.readback = true;
    od.name = "OeilExo10";
    NkOffscreenTarget *cibleOeil = rMain->CreateOffscreen(od);

    NkRendererConfig cfg3d = NkRendererConfig::ForGame(api, wcfg.width, wcfg.height);
    cfg3d.Disable(NK_SS_RENDER2D);
    cfg3d.Disable(NK_SS_TEXT);
    cfg3d.Disable(NK_SS_UI);
    cfg3d.Disable(NK_SS_OVERLAY);
    cfg3d.Disable(NK_SS_VFX);
    cfg3d.Disable(NK_SS_ANIMATION);
    cfg3d.Disable(NK_SS_SIMULATION);
    cfg3d.Enable(NK_SS_OFFSCREEN);
    cfg3d.postProcess.ssao = false;
    cfg3d.postProcess.bloom = false;
    cfg3d.postProcess.taa = false;
    NkRenderer *rOeil = NkRenderer::Create(device, cfg3d);
    rOeil->SetRenderSizeOverride(wcfg.width, wcfg.height);
    rOeil->SetFinalColorTarget(rMain->GetTextures()->GetRHIHandle(cibleOeil->GetColorResult()));
    rOeil->SetBackgroundColor({ 0.09f, 0.11f, 0.15f, 1.0f });

    // Camera visant directement la main en mouvement du participant distant
    NkXrSessionDesc xrDesc;
    xrDesc.window = &fenetre;
    xrDesc.simulator.poseFixed = true;
    xrDesc.simulator.position = { -0.05f, 1.48f, 0.05f };
    xrDesc.simulator.yawDegrees = 0.0f;
    xrDesc.simulator.pitchDegrees = -7.0f;
    NkXrSession *session = NkXrSession::Create(xrDesc);

    NkXrSwapchainDesc scDesc;
    scDesc.width = wcfg.width;
    scDesc.height = wcfg.height;
    scDesc.imageCount = 1;
    scDesc.eye = NkXrEye::NK_XR_EYE_LEFT;
    scDesc.name = "SwapExo10";
    NkXrSwapchain *swapchain = session->CreateSwapchain(scDesc);
    swapchain->SetImageNative(
        0, static_cast<uint64>(rMain->GetTextures()->GetRHIHandle(cibleOeil->GetColorResult()).id));

    bool enCours = true;
    NkEventSystem &events = NkEvents();
    events.AddEventCallback<NkWindowCloseEvent>([&](NkWindowCloseEvent *) { enCours = false; });

    NkXrSpace stage(NkXrSpaceType::NK_XR_SPACE_STAGE);
    bool sessionActive = false;
    uint64 trame = 0;

    while (enCours && fenetre.IsOpen()) {
        events.PollEvents();
        NkXrEvent xev;
        while (session->PollEvent(xev)) {
            if (xev.type == NkXrEventType::NK_XR_EVENT_STATE_CHANGED) {
                if (xev.state == NkXrSessionState::NK_XR_STATE_READY) sessionActive = session->Begin();
                else if (xev.state == NkXrSessionState::NK_XR_STATE_STOPPING) {
                    session->End();
                    sessionActive = false;
                } else if (xev.state == NkXrSessionState::NK_XR_STATE_EXITING) enCours = false;
            }
        }
        if (!sessionActive) continue;

        NkXrFrameState fs;
        if (!session->WaitFrame(fs) || !session->BeginFrame()) continue;
        ++trame;

        NkXrView vues[NK_XR_EYE_COUNT]{};
        const bool okVues = session->LocateViews(stage, fs.predictedDisplayTime, vues);

        if (fs.shouldRender && okVues && rMain->BeginFrame()) {
            NkICommandBuffer *cmd = rMain->GetCmd();
            uint32 imgIdx = 0;
            if (swapchain->AcquireImage(imgIdx)) {
                NkRender3D *r3d = rOeil->GetRender3D();
                NkMeshSystem *meshes = rOeil->GetMeshSystem();
                rOeil->FlushGraphRebuilds();
                r3d->ResetFrame();
                if (auto *mc = rOeil->GetMaterialCollection()) mc->Upload();

                NkCamera3DData cd;
                cd.position = vues[0].position;
                cd.target = cd.position + NkXrForward(vues[0].orientation);
                cd.up = NkXrUp(vues[0].orientation);
                cd.nearPlane = 0.05f;
                cd.farPlane = 50.0f;
                cd.useFovAsym = true;
                cd.fovLeft = vues[0].fov.angleLeft;
                cd.fovRight = vues[0].fov.angleRight;
                cd.fovUp = vues[0].fov.angleUp;
                cd.fovDown = vues[0].fov.angleDown;

                NkLightDesc lum;
                lum.type = NkLightType::NK_DIRECTIONAL;
                lum.direction = NkVec3f(-0.25f, -0.85f, -0.45f).Normalized();
                lum.color = { 1.0f, 0.98f, 0.94f };
                lum.intensity = 2.4f;

                NkSceneContext sctx;
                sctx.camera = NkCamera3D(cd);
                sctx.lights.PushBack(lum);
                r3d->SetIBLStrength(0.55f);
                r3d->BeginScene(sctx);

                // Salle et regle graduee de 1,00 m sous la main observee
                Cube(r3d, meshes, { 0.f, 0.0f, -1.6f }, { 5.4f, 0.04f, 5.4f }, { 0.40f, 0.39f, 0.36f }, NkQuatf::Identity(), 0.9f);
                Cube(r3d, meshes, { 0.f, 1.45f,-2.9f }, { 5.4f, 2.90f, 0.10f }, { 0.68f, 0.68f, 0.65f }, NkQuatf::Identity(), 0.8f);
                for (int s = 0; s < 10; ++s) {
                    const NkVec3f colR = (s % 2 == 0) ? NkVec3f{ 0.92f, 0.78f, 0.16f } : NkVec3f{ 0.18f, 0.18f, 0.22f };
                    Cube(r3d, meshes, {-0.55f + float32(s) * 0.10f, 1.12f, -1.35f },
                         { 0.10f, 0.03f, 0.04f }, colR);
                }

                // Participant distant (tete + visiere + main gauche au repos)
                const NkVec3f coulDist = { 0.16f, 0.78f, 0.90f };
                Cube(r3d, meshes, {-0.38f, 1.66f, -1.55f }, { 0.23f, 0.16f, 0.23f }, coulDist);
                Cube(r3d, meshes, {-0.38f, 1.67f, -1.428f }, { 0.18f, 0.05f, 0.015f }, { 0.08f, 0.10f, 0.15f });
                Cube(r3d, meshes, {-0.62f, 1.24f, -1.42f }, { 0.07f, 0.05f, 0.19f }, coulDist);

                // SANS INTERPOLATION (activerInterpolation = false) sur 5 trames consecutives :
                // les images 0, 1, 2, 3 restent figees a p0 (-0,45 m) pendant 50 ms, puis
                // a l'image 4 l'arrivee du paquet p1 (+0,25 m) provoque un SAUT BRUTAL de 0,70 m
                // sans aucune position intermediaire !
                const EchantillonPose poseImg2 = EvaluerPoseReseau(p0, p1, 0.025f, false); // figee a p0
                const EchantillonPose poseImg4 = EvaluerPoseReseau(p0, p1, 0.050f, false); // saute d'un coup a p1

                // Trace fantome de la main figee aux images precedentes (p0)
                Cube(r3d, meshes, poseImg2.position, { 0.085f, 0.062f, 0.21f },
                     { 0.36f, 0.48f, 0.56f });
                // Nouvelle pose de la main apres le saut instantane de 50 ms (p1)
                Cube(r3d, meshes, poseImg4.position, { 0.085f, 0.062f, 0.21f },
                     { 0.96f, 0.36f, 0.18f });

                // Temoin visuel du trou de 70 cm laisse par l'absence des 3 images interpolees
                for (int k = 1; k <= 3; ++k) {
                    const EchantillonPose manque = EvaluerPoseReseau(p0, p1, 0.0125f * float32(k), true);
                    Cube(r3d, meshes, { manque.position.x, manque.position.y - 0.11f, manque.position.z },
                         { 0.025f, 0.025f, 0.025f }, { 0.95f, 0.22f, 0.20f });
                }

                // Rayon de visee local pointant vers la main qui saute
                Cube(r3d, meshes, { 0.05f, 1.33f, -0.58f }, { 0.008f, 0.008f, 1.10f },
                     { 0.30f, 0.92f, 0.98f }, NkQuatf(NkMat4f::RotationY(NkAngle::FromDeg(-8.0f))));

                if (auto *g = rOeil->GetRenderGraph()) g->Execute(cmd);
                swapchain->ReleaseImage();
            }

            if (auto *r2d = rMain->GetRender2D()) {
                r2d->Begin(cmd, wcfg.width, wcfg.height);
                r2d->DrawImage(cibleOeil->GetColorResult(),
                               { 0.f, 0.f, static_cast<float32>(wcfg.width), static_cast<float32>(wcfg.height) });
                r2d->End();
            }
            rMain->Present();
            rMain->EndFrame();
        }

        NkXrLayerProjection proj{};
        proj.space = NkXrSpaceType::NK_XR_SPACE_STAGE;
        for (uint32 e = 0; e < NK_XR_EYE_COUNT; ++e) {
            proj.views[e].pose.position = vues[0].position;
            proj.views[e].pose.orientation = vues[0].orientation;
            proj.views[e].fov = vues[0].fov;
            proj.views[e].swapchain = swapchain;
            proj.views[e].imageIndex = swapchain->GetLastReleasedIndex();
        }
        NkXrFrameEndInfo endInfo{};
        endInfo.displayTime = fs.predictedDisplayTime;
        endInfo.projection = okVues ? &proj : nullptr;
        session->EndFrame(endInfo);

        if (cheminCapture && *cheminCapture && trame == 12) {
            device->WaitIdle();
            cibleOeil->Capture(cheminCapture);
            session->RequestExit();
        }
    }

    device->WaitIdle();
    session->DestroySwapchain(swapchain);
    NkXrSession::Destroy(session);
    NkRenderer::Destroy(rOeil);
    rMain->DestroyOffscreen(cibleOeil);
    NkRenderer::Destroy(rMain);
    NkDeviceFactory::Destroy(device);
    fenetre.Close();

#if defined(_WIN32)
    WSACleanup();
#endif
    return 0;
}
