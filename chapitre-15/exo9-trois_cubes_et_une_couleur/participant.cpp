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
#include "NKRenderer/Tools/Shadow/NkVirtualShadowMaps.h"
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

static void ConfigureAppData(NkAppData &d) { d.appName = "ParticipantTroisCubesVR"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

// Format binaire fait a la main (92 octets par personne) :
// 8 octets d'en-tete (idExpediteur + numeroTrame) + 3 poses de 28 octets.
#pragma pack(push, 1)
struct PoseReseau {
    float32 px, py, pz;
    float32 qx, qy, qz, qw;
};

struct PaquetParticipant {
    uint32 idExpediteur;
    uint32 numeroTrame;
    PoseReseau tete;
    PoseReseau mainGauche;
    PoseReseau mainDroite;
};
#pragma pack(pop)

static_assert(sizeof(PoseReseau) == 28, "Une pose reseau doit faire 28 octets");
static_assert(sizeof(PaquetParticipant) == 92, "Un paquet participant doit faire 92 octets");

struct EtatParticipantDistant {
    bool   actif = false;
    uint32 id = 0;
    uint32 dernierNumeroTrame = 0;
    NkVec3f posTete{};
    NkQuatf rotTete = NkQuatf::Identity();
    NkVec3f posMainG{};
    NkQuatf rotMainG = NkQuatf::Identity();
    NkVec3f posMainD{};
    NkQuatf rotMainD = NkQuatf::Identity();
};

void FermerSocket(SocketNat s) {
    if (s == kSocketInvalide) return;
#if defined(_WIN32)
    ::closesocket(s);
#else
    ::close(s);
#endif
}

SocketNat OuvrirSocketUdpNonBloquant(uint16 portLocal) {
    SocketNat s = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == kSocketInvalide) return kSocketInvalide;

    int oui = 1;
    ::setsockopt(s, SOL_SOCKET, SO_REUSEADDR,
                 reinterpret_cast<const char *>(&oui), sizeof(oui));
#if defined(_WIN32)
    u_long nb = 1;
    ::ioctlsocket(s, FIONBIO, &nb);
#else
    const int fl = ::fcntl(s, F_GETFL, 0);
    if (fl >= 0) ::fcntl(s, F_SETFL, fl | O_NONBLOCK);
#endif

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(portLocal);
    if (::bind(s, reinterpret_cast<const sockaddr *>(&addr), sizeof(addr)) < 0) {
        FermerSocket(s);
        return kSocketInvalide;
    }
    return s;
}

void EnvoyerPaquetPose(SocketNat sock, uint16 portDest, const PaquetParticipant &pkt) {
    if (sock == kSocketInvalide) return;
    sockaddr_in dest{};
    dest.sin_family = AF_INET;
    dest.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    dest.sin_port = htons(portDest);
    ::sendto(sock, reinterpret_cast<const char *>(&pkt), sizeof(pkt), 0,
             reinterpret_cast<const sockaddr *>(&dest), sizeof(dest));
}

PoseReseau EncoderPose(const NkVec3f &pos, const NkQuatf &rot) {
    return { pos.x, pos.y, pos.z, rot.x, rot.y, rot.z, rot.w };
}

NkQuatf QuatEulerDeg(float32 pitchDeg, float32 yawDeg, float32 rollDeg = 0.0f) {
    const NkMat4f m = NkMat4f::RotationY(NkAngle::FromDeg(yawDeg)) *
                      NkMat4f::RotationX(NkAngle::FromDeg(pitchDeg)) *
                      NkMat4f::RotationZ(NkAngle::FromDeg(rollDeg));
    return NkQuatf(m).Normalized();
}

// Couleur propre a chaque participant pour savoir immediatement qui est qui
NkVec3f CouleurDuParticipant(uint32 id) {
    switch (id % 4u) {
        case 1u: return { 0.94f, 0.42f, 0.18f }; // Corail chaud (Participant A)
        case 2u: return { 0.16f, 0.78f, 0.90f }; // Turquoise vif (Participant B)
        case 3u: return { 0.26f, 0.84f, 0.42f }; // Vert emeraude (Participant C)
        default: return { 0.86f, 0.68f, 0.20f };
    }
}

void SoumettreCubeOriente(NkRender3D *r3d, NkMeshSystem *meshes,
                          const NkMat4f &basePose, const NkVec3f &decalageLocal,
                          const NkVec3f &taille, const NkVec3f &couleur,
                          float32 rugosite = 0.45f, bool ombre = true) {
    const NkMat4f mat = basePose * NkMat4f::Translate(decalageLocal) * NkMat4f::Scale(taille);
    NkDrawCall3D dc;
    dc.mesh = meshes->GetCube();
    dc.transform = mat;
    dc.aabb = NkAABB::Unit().Transformed(mat);
    dc.tint = couleur;
    dc.metallic = 0.05f;
    dc.roughness = rugosite;
    dc.castShadow = ombre;
    r3d->Submit(dc);
}

// Dessine un participant distant avec exactement trois cubes orientes
// (une tete aplatie + deux mains allongees) et un repere de regard bien lisible
// sur la face avant (-Z local dans la convention NKXR) du cube de tete.
void DessinerParticipantTroisCubes(NkRender3D *r3d, NkMeshSystem *meshes,
                                   const EtatParticipantDistant &p) {
    if (!p.actif) return;
    const NkVec3f coul = CouleurDuParticipant(p.id);
    const NkVec3f coulMains = {
        NkClamp(coul.x * 0.88f + 0.08f, 0.f, 1.f),
        NkClamp(coul.y * 0.88f + 0.08f, 0.f, 1.f),
        NkClamp(coul.z * 0.88f + 0.08f, 0.f, 1.f)
    };

    // 1. Cube de tete aplati, oriente par le quaternion recu
    const NkMat4f baseTete = NkMat4f::Translate(p.posTete) * p.rotTete.ToMat4();
    SoumettreCubeOriente(r3d, meshes, baseTete, { 0.f, 0.f, 0.f },
                         { 0.24f, 0.17f, 0.24f }, coul, 0.42f, true);

    // Repere de direction de regard sur la face avant (-Z local) du cube de tete :
    // visiere sombre + deux pupilles claires + pointe directionnelle avant
    SoumettreCubeOriente(r3d, meshes, baseTete, { 0.00f,  0.015f, -0.124f },
                         { 0.19f, 0.055f, 0.016f }, { 0.08f, 0.10f, 0.15f }, 0.25f, false);
    SoumettreCubeOriente(r3d, meshes, baseTete, {-0.052f, 0.015f, -0.133f },
                         { 0.036f, 0.028f, 0.008f }, { 0.96f, 0.98f, 1.00f }, 0.20f, false);
    SoumettreCubeOriente(r3d, meshes, baseTete, { 0.052f, 0.015f, -0.133f },
                         { 0.036f, 0.028f, 0.008f }, { 0.96f, 0.98f, 1.00f }, 0.20f, false);
    SoumettreCubeOriente(r3d, meshes, baseTete, { 0.00f, -0.030f, -0.136f },
                         { 0.032f, 0.032f, 0.040f }, { 0.98f, 0.88f, 0.26f }, 0.30f, false);

    // 2. Cube allonge de la main gauche
    const NkMat4f baseMainG = NkMat4f::Translate(p.posMainG) * p.rotMainG.ToMat4();
    SoumettreCubeOriente(r3d, meshes, baseMainG, { 0.f, 0.f, 0.f },
                         { 0.075f, 0.055f, 0.20f }, coulMains, 0.40f, true);

    // 3. Cube allonge de la main droite
    const NkMat4f baseMainD = NkMat4f::Translate(p.posMainD) * p.rotMainD.ToMat4();
    SoumettreCubeOriente(r3d, meshes, baseMainD, { 0.f, 0.f, 0.f },
                         { 0.075f, 0.055f, 0.20f }, coulMains, 0.40f, true);
}

void DessinerSallePartagee(NkRender3D *r3d, NkMeshSystem *meshes) {
    const NkMat4f id = NkMat4f::Identity();
    // Sol, plafond et murs avec reperes asymetriques pour reconnaitre le meme moment partage
    SoumettreCubeOriente(r3d, meshes, id, { 0.f, -0.02f, 0.f }, { 5.6f, 0.04f, 5.6f },
                         { 0.44f, 0.42f, 0.39f }, 0.88f, false);
    SoumettreCubeOriente(r3d, meshes, id, { 0.f,  2.92f, 0.f }, { 5.6f, 0.04f, 5.6f },
                         { 0.82f, 0.82f, 0.80f }, 0.88f, false);
    // Mur Nord (-Z) et Mur Sud (+Z)
    SoumettreCubeOriente(r3d, meshes, id, { 0.f, 1.45f, -2.80f }, { 5.6f, 2.90f, 0.10f },
                         { 0.72f, 0.71f, 0.67f }, 0.80f, false);
    SoumettreCubeOriente(r3d, meshes, id, { 0.f, 1.45f,  2.80f }, { 5.6f, 2.90f, 0.10f },
                         { 0.70f, 0.68f, 0.65f }, 0.80f, false);
    // Mur Ouest (-X) avec tableau ardoise, Mur Est (+X) avec colonne ocre
    SoumettreCubeOriente(r3d, meshes, id, {-2.80f, 1.45f, 0.f }, { 0.10f, 2.90f, 5.6f },
                         { 0.66f, 0.70f, 0.73f }, 0.80f, false);
    SoumettreCubeOriente(r3d, meshes, id, { 2.80f, 1.45f, 0.f }, { 0.10f, 2.90f, 5.6f },
                         { 0.73f, 0.69f, 0.64f }, 0.80f, false);

    // Tableau mural a l'Ouest (-X) et etagere repere a l'Est (+X)
    SoumettreCubeOriente(r3d, meshes, id, {-2.73f, 1.55f, 0.0f }, { 0.04f, 0.95f, 1.60f },
                         { 0.20f, 0.34f, 0.30f }, 0.60f, false);
    SoumettreCubeOriente(r3d, meshes, id, { 2.55f, 1.10f, 0.0f }, { 0.36f, 2.20f, 0.48f },
                         { 0.54f, 0.44f, 0.32f }, 0.65f, true);

    // Table centrale partagee entre les participants + objet dore pose dessus
    SoumettreCubeOriente(r3d, meshes, id, { 0.0f, 0.74f, 0.0f }, { 1.10f, 0.05f, 0.76f },
                         { 0.64f, 0.50f, 0.34f }, 0.55f, true);
    for (int sx = -1; sx <= 1; sx += 2) {
        for (int sz = -1; sz <= 1; sz += 2) {
            SoumettreCubeOriente(r3d, meshes, id,
                                 { sx * 0.48f, 0.36f, sz * 0.31f },
                                 { 0.06f, 0.72f, 0.06f }, { 0.28f, 0.24f, 0.20f }, 0.6f, true);
        }
    }
    SoumettreCubeOriente(r3d, meshes, id, {-0.18f, 0.84f, 0.06f }, { 0.14f, 0.14f, 0.14f },
                         { 0.95f, 0.78f, 0.20f }, 0.30f, true);
}

// Construit les paquets reseau de l'instant partage pour les 3 participants
PaquetParticipant ConstruirePaquetInstantPartage(uint32 id, uint32 trame) {
    PaquetParticipant pkt{};
    pkt.idExpediteur = id;
    pkt.numeroTrame = trame;

    if (id == 1u) {
        // Machine A (au Sud, z = +1.55 m) regarde vers le Nord (-Z) vers B et C
        pkt.tete       = EncoderPose({ 0.00f, 1.64f,  1.55f }, QuatEulerDeg(-6.0f, 4.0f));
        pkt.mainGauche = EncoderPose({-0.26f, 1.24f,  1.18f }, QuatEulerDeg(10.0f, -12.0f));
        pkt.mainDroite = EncoderPose({ 0.24f, 1.46f,  1.12f }, QuatEulerDeg(32.0f,  16.0f, -12.0f));
    } else if (id == 2u) {
        // Machine B (au Nord-Ouest, z = -1.35 m) regarde vers le Sud (+Z) vers A
        pkt.tete       = EncoderPose({-0.24f, 1.64f, -1.35f }, QuatEulerDeg(-6.0f, -172.0f));
        pkt.mainGauche = EncoderPose({ 0.06f, 1.26f, -0.98f }, QuatEulerDeg( 8.0f, -165.0f));
        pkt.mainDroite = EncoderPose({-0.54f, 1.54f, -0.96f }, QuatEulerDeg(38.0f, -180.0f, 15.0f));
    } else {
        // Participant C (a l'Est de la table, x = +0.50 m) tourne la tete vers le cube dore
        pkt.tete       = EncoderPose({ 0.50f, 1.56f, -0.05f }, QuatEulerDeg(-10.0f, 68.0f));
        pkt.mainGauche = EncoderPose({ 0.36f, 1.18f,  0.16f }, QuatEulerDeg(  6.0f, 58.0f));
        pkt.mainDroite = EncoderPose({ 0.32f, 1.28f, -0.22f }, QuatEulerDeg( 18.0f, 76.0f));
    }
    return pkt;
}

void RecevoirEtFiltrerPaquets(SocketNat sockRx, uint32 monIdentifiant,
                              EtatParticipantDistant *table, int maxEntrees) {
    for (;;) {
        PaquetParticipant pkt{};
        sockaddr_in src{};
#if defined(_WIN32)
        int srcLen = sizeof(src);
#else
        socklen_t srcLen = sizeof(src);
#endif
        const int lu = static_cast<int>(::recvfrom(
            sockRx, reinterpret_cast<char *>(&pkt), sizeof(pkt), 0,
            reinterpret_cast<sockaddr *>(&src), &srcLen));
        if (lu < 0) {
#if defined(_WIN32)
            if (WSAGetLastError() == WSAEWOULDBLOCK) break;
#else
            if (errno == EAGAIN || errno == EWOULDBLOCK) break;
#endif
            break;
        }
        if (lu != static_cast<int>(sizeof(PaquetParticipant))) continue;

        // FILTRE INDISPENSABLE : ignorer tout paquet portant notre propre identifiant
        // (sinon on dessine notre propre cube de tete autour de nos yeux !)
        if (pkt.idExpediteur == monIdentifiant) {
            continue;
        }

        int slot = -1;
        for (int i = 0; i < maxEntrees; ++i) {
            if (table[i].actif && table[i].id == pkt.idExpediteur) {
                slot = i;
                break;
            }
        }
        if (slot < 0) {
            for (int i = 0; i < maxEntrees; ++i) {
                if (!table[i].actif) {
                    slot = i;
                    table[i].actif = true;
                    table[i].id = pkt.idExpediteur;
                    table[i].dernierNumeroTrame = 0;
                    break;
                }
            }
        }
        if (slot < 0) continue;

        // Rejet des paquets arrives dans le desordre ou dupliques
        if (pkt.numeroTrame <= table[slot].dernierNumeroTrame) {
            continue;
        }
        table[slot].dernierNumeroTrame = pkt.numeroTrame;
        table[slot].posTete  = { pkt.tete.px, pkt.tete.py, pkt.tete.pz };
        table[slot].rotTete  = NkQuatf(pkt.tete.qx, pkt.tete.qy, pkt.tete.qz, pkt.tete.qw).Normalized();
        table[slot].posMainG = { pkt.mainGauche.px, pkt.mainGauche.py, pkt.mainGauche.pz };
        table[slot].rotMainG = NkQuatf(pkt.mainGauche.qx, pkt.mainGauche.qy,
                                       pkt.mainGauche.qz, pkt.mainGauche.qw).Normalized();
        table[slot].posMainD = { pkt.mainDroite.px, pkt.mainDroite.py, pkt.mainDroite.pz };
        table[slot].rotMainD = NkQuatf(pkt.mainDroite.qx, pkt.mainDroite.qy,
                                       pkt.mainDroite.qz, pkt.mainDroite.qw).Normalized();
    }
}

} // namespace

int nkmain(const NkEntryState &) {
#if defined(_WIN32)
    WSADATA wsa{};
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif

    // EXO9_ROLE = "A" (id=1, port 17791) ou "B" (id=2, port 17792)
    const char *roleEnv = std::getenv("EXO9_ROLE");
    const bool estVueB  = (roleEnv && (roleEnv[0] == 'B' || roleEnv[0] == 'b'));
    const uint32 monIdentifiant = estVueB ? 2u : 1u;
    const uint16 monPort        = estVueB ? 17792 : 17791;
    const char *cheminCapture   = std::getenv("EXO9_CAPTURE");

    SocketNat sockRx = OuvrirSocketUdpNonBloquant(monPort);
    SocketNat sockTx = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

    // Diffusion UDP reelle des 3 participants (dont notre propre paquet diffuse,
    // que RecevoirEtFiltrerPaquets doit explicitement ecarter !)
    for (uint32 id = 1u; id <= 3u; ++id) {
        const PaquetParticipant pkt = ConstruirePaquetInstantPartage(id, 42u);
        EnvoyerPaquetPose(sockTx, monPort, pkt);
    }
    NkChrono::SleepMilliseconds(5);

    EtatParticipantDistant distants[8]{};
    RecevoirEtFiltrerPaquets(sockRx, monIdentifiant, distants, 8);

    // Pose locale de la machine courante au meme instant partage T (trame 42)
    const PaquetParticipant maPose = ConstruirePaquetInstantPartage(monIdentifiant, 42u);

    NkWindowConfig wcfg;
    wcfg.title = estVueB ? "Chapitre 15 - Exo 9 : Vue Machine B" : "Chapitre 15 - Exo 9 : Vue Machine A";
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
    od.name = "OeilExo9";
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
    cfg3d.shadow.resolution = 1024;
    cfg3d.shadow.cascadeCount = 2;
    NkRenderer *rOeil = NkRenderer::Create(device, cfg3d);
    rOeil->SetRenderSizeOverride(wcfg.width, wcfg.height);
    rOeil->SetFinalColorTarget(rMain->GetTextures()->GetRHIHandle(cibleOeil->GetColorResult()));
    rOeil->SetBackgroundColor({ 0.10f, 0.12f, 0.16f, 1.0f });
    if (auto *sh = rOeil->GetShadow()) sh->GetConfig().autoFitDirectional = true;

    NkXrSessionDesc xrDesc;
    xrDesc.window = &fenetre;
    xrDesc.simulator.poseFixed = true;
    xrDesc.simulator.position = { maPose.tete.px, maPose.tete.py, maPose.tete.pz };
    xrDesc.simulator.yawDegrees = estVueB ? -172.0f : 4.0f;
    xrDesc.simulator.pitchDegrees = -7.0f;
    NkXrSession *session = NkXrSession::Create(xrDesc);

    NkXrSwapchainDesc scDesc;
    scDesc.width = wcfg.width;
    scDesc.height = wcfg.height;
    scDesc.imageCount = 1;
    scDesc.eye = NkXrEye::NK_XR_EYE_LEFT;
    scDesc.name = "SwapExo9";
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

        RecevoirEtFiltrerPaquets(sockRx, monIdentifiant, distants, 8);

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

                NkLightDesc soleil;
                soleil.type = NkLightType::NK_DIRECTIONAL;
                soleil.direction = NkVec3f(-0.35f, -0.86f, -0.36f).Normalized();
                soleil.color = { 1.0f, 0.97f, 0.92f };
                soleil.intensity = 2.4f;
                soleil.castShadow = true;

                NkLightDesc appoint;
                appoint.type = NkLightType::NK_POINT;
                appoint.position = { 0.0f, 2.65f, 0.0f };
                appoint.color = { 0.96f, 0.97f, 1.00f };
                appoint.intensity = 9.0f;
                appoint.range = 8.0f;

                NkSceneContext sctx;
                sctx.camera = NkCamera3D(cd);
                sctx.lights.PushBack(soleil);
                sctx.lights.PushBack(appoint);
                r3d->SetIBLStrength(0.50f);
                r3d->BeginScene(sctx);

                DessinerSallePartagee(r3d, meshes);

                // Dessin de nos deux mains locales (jamais notre propre tete !)
                const NkVec3f maCouleur = CouleurDuParticipant(monIdentifiant);
                const NkMat4f maMainG =
                    NkMat4f::Translate({ maPose.mainGauche.px, maPose.mainGauche.py, maPose.mainGauche.pz }) *
                    NkQuatf(maPose.mainGauche.qx, maPose.mainGauche.qy,
                            maPose.mainGauche.qz, maPose.mainGauche.qw).Normalized().ToMat4();
                const NkMat4f maMainD =
                    NkMat4f::Translate({ maPose.mainDroite.px, maPose.mainDroite.py, maPose.mainDroite.pz }) *
                    NkQuatf(maPose.mainDroite.qx, maPose.mainDroite.qy,
                            maPose.mainDroite.qz, maPose.mainDroite.qw).Normalized().ToMat4();
                SoumettreCubeOriente(r3d, meshes, maMainG, { 0.f, 0.f, 0.f },
                                     { 0.070f, 0.052f, 0.19f }, maCouleur, 0.40f, true);
                SoumettreCubeOriente(r3d, meshes, maMainD, { 0.f, 0.f, 0.f },
                                     { 0.070f, 0.052f, 0.19f }, maCouleur, 0.40f, true);

                // Dessin des participants distants (trois cubes orientes + visiere + couleur)
                for (int i = 0; i < 8; ++i) {
                    DessinerParticipantTroisCubes(r3d, meshes, distants[i]);
                }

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

    FermerSocket(sockTx);
    FermerSocket(sockRx);
#if defined(_WIN32)
    WSACleanup();
#endif
    return 0;
}
