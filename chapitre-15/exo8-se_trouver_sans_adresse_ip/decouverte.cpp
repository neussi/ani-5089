#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKEvent/NkKeyboardEvent.h"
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

#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace nkentseu;
using namespace nkentseu::math;
using namespace nkentseu::renderer;
using namespace nkentseu::xr;

static void ConfigureAppData(NkAppData &d) { d.appName = "DecouverteReseauVR"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

// Deux ports distincts : un port dedie aux balises de decouverte LAN (1 Hz)
// et un port distinct pour le trafic temps reel de la salle partagee.
constexpr uint16 kPortDecouverte = 17778;
constexpr uint16 kPortJeuDefaut  = 7777;
constexpr int64  kIntervalleBaliseMs = 1000;
constexpr int64  kPeremptionHoteMs   = 3000;
constexpr uint32 kMagiqueBalise      = 0x4E4B4453u; // "NKDS"

#pragma pack(push, 1)
struct PaquetBalise {
    uint32 magique;
    uint16 portJeu;
    char   nomHote[32];
};
#pragma pack(pop)

struct HoteDecouvert {
    char   nom[32];
    char   adresseIp[32];
    uint16 portJeu;
    int64  dernierInstantMs;
    bool   saisieManuelle;
};

void FermerSocket(SocketNat s) {
    if (s == kSocketInvalide) return;
#if defined(_WIN32)
    ::closesocket(s);
#else
    ::close(s);
#endif
}

bool PasserSocketNonBloquant(SocketNat s) {
#if defined(_WIN32)
    u_long mode = 1;
    return ::ioctlsocket(s, FIONBIO, &mode) == 0;
#else
    const int flags = ::fcntl(s, F_GETFL, 0);
    if (flags < 0) return false;
    return ::fcntl(s, F_SETFL, flags | O_NONBLOCK) == 0;
#endif
}

SocketNat OuvrirSocketReceptionBalises(uint16 portBalise) {
    SocketNat s = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == kSocketInvalide) return kSocketInvalide;

    int oui = 1;
    ::setsockopt(s, SOL_SOCKET, SO_REUSEADDR,
                 reinterpret_cast<const char *>(&oui), sizeof(oui));
    ::setsockopt(s, SOL_SOCKET, SO_BROADCAST,
                 reinterpret_cast<const char *>(&oui), sizeof(oui));

    // Socket strictement non bloquant : ne fige jamais la boucle VR de 11 ms
    if (!PasserSocketNonBloquant(s)) {
        FermerSocket(s);
        return kSocketInvalide;
    }

    sockaddr_in local{};
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    local.sin_port = htons(portBalise);

    if (::bind(s, reinterpret_cast<const sockaddr *>(&local), sizeof(local)) < 0) {
        FermerSocket(s);
        return kSocketInvalide;
    }
    return s;
}

SocketNat OuvrirSocketEmissionBalise() {
    SocketNat s = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == kSocketInvalide) return kSocketInvalide;

    int oui = 1;
    ::setsockopt(s, SOL_SOCKET, SO_BROADCAST,
                 reinterpret_cast<const char *>(&oui), sizeof(oui));
    PasserSocketNonBloquant(s);
    return s;
}

void EmettreBalise(SocketNat sockTx, uint16 portBalise,
                   const char *nomHote, uint16 portJeu, bool diffusionLan) {
    if (sockTx == kSocketInvalide) return;
    PaquetBalise pkt{};
    pkt.magique = kMagiqueBalise;
    pkt.portJeu = portJeu;
    std::snprintf(pkt.nomHote, sizeof(pkt.nomHote), "%s", nomHote);

    sockaddr_in dest{};
    dest.sin_family = AF_INET;
    dest.sin_port = htons(portBalise);
    dest.sin_addr.s_addr = htonl(diffusionLan ? INADDR_BROADCAST : INADDR_LOOPBACK);

    ::sendto(sockTx, reinterpret_cast<const char *>(&pkt), sizeof(pkt), 0,
             reinterpret_cast<const sockaddr *>(&dest), sizeof(dest));
}

class AnnuaireDecouverte {
public:
    static constexpr int kMaxHotes = 16;

    void RecevoirBalisesNonBloquant(SocketNat sockRx, int64 maintenantMs) {
        if (sockRx == kSocketInvalide) return;

        for (;;) {
            PaquetBalise pkt{};
            sockaddr_in src{};
#if defined(_WIN32)
            int srcLen = sizeof(src);
#else
            socklen_t srcLen = sizeof(src);
#endif
            const int n = static_cast<int>(::recvfrom(
                sockRx, reinterpret_cast<char *>(&pkt), sizeof(pkt), 0,
                reinterpret_cast<sockaddr *>(&src), &srcLen));

            if (n < 0) {
#if defined(_WIN32)
                if (WSAGetLastError() == WSAEWOULDBLOCK) break;
#else
                if (errno == EAGAIN || errno == EWOULDBLOCK) break;
#endif
                break;
            }
            if (n != static_cast<int>(sizeof(PaquetBalise)) ||
                pkt.magique != kMagiqueBalise) {
                continue;
            }

            char ipStr[32]{};
            ::inet_ntop(AF_INET, &src.sin_addr, ipStr, sizeof(ipStr));
            pkt.nomHote[sizeof(pkt.nomHote) - 1] = '\0';

            EnregistrerOuRafraichir(pkt.nomHote, ipStr, pkt.portJeu,
                                    maintenantMs, false);
        }
    }

    // Dedoublonnage par (adresse IP, port de jeu) et rafraichissement de l'age
    void EnregistrerOuRafraichir(const char *nom, const char *ip,
                                 uint16 portJeu, int64 maintenantMs,
                                 bool manuel) {
        for (int i = 0; i < mNbHotes; ++i) {
            if (std::strcmp(mHotes[i].adresseIp, ip) == 0 &&
                mHotes[i].portJeu == portJeu) {
                std::snprintf(mHotes[i].nom, sizeof(mHotes[i].nom), "%s", nom);
                mHotes[i].dernierInstantMs = maintenantMs;
                if (manuel) mHotes[i].saisieManuelle = true;
                return;
            }
        }
        if (mNbHotes >= kMaxHotes) return;
        HoteDecouvert &h = mHotes[mNbHotes++];
        std::snprintf(h.nom, sizeof(h.nom), "%s", nom);
        std::snprintf(h.adresseIp, sizeof(h.adresseIp), "%s", ip);
        h.portJeu = portJeu;
        h.dernierInstantMs = maintenantMs;
        h.saisieManuelle = manuel;
    }

    // Eviction automatique des hotes silencieux au-dela de kPeremptionHoteMs
    void PurgerHotesSilencieux(int64 maintenantMs) {
        int dst = 0;
        for (int i = 0; i < mNbHotes; ++i) {
            const int64 age = maintenantMs - mHotes[i].dernierInstantMs;
            if (mHotes[i].saisieManuelle || age <= kPeremptionHoteMs) {
                if (dst != i) mHotes[dst] = mHotes[i];
                ++dst;
            }
        }
        mNbHotes = dst;
    }

    // Saisie manuelle de secours "IP:PORT" (ou "IP" -> port de jeu par defaut)
    bool AjouterAdresseManuelle(const char *saisie, int64 maintenantMs) {
        if (!saisie || !*saisie) return false;
        char ip[32]{};
        uint16 port = kPortJeuDefaut;

        const char *deuxPoints = std::strchr(saisie, ':');
        if (deuxPoints != nullptr) {
            const usize lenIp = static_cast<usize>(deuxPoints - saisie);
            if (lenIp == 0 || lenIp >= sizeof(ip)) return false;
            std::memcpy(ip, saisie, lenIp);
            ip[lenIp] = '\0';
            const int p = std::atoi(deuxPoints + 1);
            if (p <= 0 || p > 65535) return false;
            port = static_cast<uint16>(p);
        } else {
            std::snprintf(ip, sizeof(ip), "%s", saisie);
        }

        in_addr addrTest{};
        if (::inet_pton(AF_INET, ip, &addrTest) != 1) {
            return false;
        }
        EnregistrerOuRafraichir("secours-manuel", ip, port, maintenantMs, true);
        return true;
    }

    bool ExporterListeTxt(const char *chemin, int64 maintenantMs) const {
        FILE *f = std::fopen(chemin, "w");
        if (!f) return false;
        for (int i = 0; i < mNbHotes; ++i) {
            if (mHotes[i].saisieManuelle) continue;
            int64 age = maintenantMs - mHotes[i].dernierInstantMs;
            if (age < 0) age = 0;
            std::fprintf(f, "hote : %s, port : %u, age : %lld\n",
                         mHotes[i].nom,
                         static_cast<unsigned>(mHotes[i].portJeu),
                         static_cast<long long>(age));
        }
        std::fclose(f);
        return true;
    }

    int NbHotes() const { return mNbHotes; }
    const HoteDecouvert &Hote(int i) const { return mHotes[i]; }

private:
    HoteDecouvert mHotes[kMaxHotes]{};
    int mNbHotes = 0;
};

// Rendu 3D sobre d'une salle et du panneau de connexion avec champ de secours
void Pave3D(NkRender3D *r3d, NkMeshSystem *meshes, const NkVec3f &centre,
            const NkVec3f &taille, const NkVec3f &teinte, float32 rug = 0.65f) {
    NkDrawCall3D dc;
    dc.mesh = meshes->GetCube();
    dc.transform = NkMat4f::Translate(centre) * NkMat4f::Scale(taille);
    dc.aabb = { centre - taille * 0.5f, centre + taille * 0.5f };
    dc.tint = teinte;
    dc.metallic = 0.0f;
    dc.roughness = rug;
    dc.castShadow = false;
    r3d->Submit(dc);
}

struct BarreSeg { float32 cx, cy, wx, hy; };

int GlypheBarres(char c, BarreSeg out[6]) {
    if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    constexpr float32 e = 0.18f;
    auto B = [](float32 x, float32 y, float32 w, float32 h) -> BarreSeg {
        return { x, y, w, h };
    };
    const BarreSeg H = B(0.0f, 0.41f, 0.95f, e);
    const BarreSeg M = B(0.0f, 0.00f, 0.90f, e);
    const BarreSeg S = B(0.0f,-0.41f, 0.95f, e);
    const BarreSeg G = B(-0.39f,0.0f, e, 0.98f);
    const BarreSeg D = B( 0.39f,0.0f, e, 0.98f);
    const BarreSeg GH= B(-0.39f,0.22f,e, 0.54f);
    const BarreSeg GB= B(-0.39f,-0.22f,e,0.54f);
    const BarreSeg DH= B( 0.39f,0.22f,e, 0.54f);
    const BarreSeg DB= B( 0.39f,-0.22f,e,0.54f);
    const BarreSeg VC= B( 0.00f,0.0f, e, 0.98f);
    switch (c) {
        case 'A': out[0]=H; out[1]=M; out[2]=G; out[3]=D; return 4;
        case 'B': out[0]=H; out[1]=M; out[2]=S; out[3]=G; out[4]=D; return 5;
        case 'C': out[0]=H; out[1]=S; out[2]=G; return 3;
        case 'D': out[0]=H; out[1]=S; out[2]=G; out[3]=D; return 4;
        case 'E': out[0]=H; out[1]=M; out[2]=S; out[3]=G; return 4;
        case 'F': out[0]=H; out[1]=M; out[2]=G; return 3;
        case 'G': out[0]=H; out[1]=S; out[2]=G; out[3]=DB; out[4]=B(0.18f,0.f,0.55f,e); return 5;
        case 'H': out[0]=M; out[1]=G; out[2]=D; return 3;
        case 'I': out[0]=H; out[1]=S; out[2]=VC; return 3;
        case 'K': out[0]=G; out[1]=M; out[2]=B(0.28f,0.24f,e,0.50f); out[3]=B(0.28f,-0.24f,e,0.50f); return 4;
        case 'L': out[0]=G; out[1]=S; return 2;
        case 'M': out[0]=G; out[1]=D; out[2]=H; out[3]=B(0.f,0.16f,e,0.62f); return 4;
        case 'N': out[0]=G; out[1]=D; out[2]=H; return 3;
        case 'O': case '0': out[0]=H; out[1]=S; out[2]=G; out[3]=D; return 4;
        case 'P': out[0]=H; out[1]=M; out[2]=G; out[3]=DH; return 4;
        case 'R': out[0]=H; out[1]=M; out[2]=G; out[3]=DH; out[4]=B(0.24f,-0.24f,e,0.52f); return 5;
        case 'S': case '5': out[0]=H; out[1]=M; out[2]=S; out[3]=GH; out[4]=DB; return 5;
        case 'T': out[0]=H; out[1]=VC; return 2;
        case 'U': case 'V': out[0]=S; out[1]=G; out[2]=D; return 3;
        case 'Z': case '2': out[0]=H; out[1]=M; out[2]=S; out[3]=DH; out[4]=GB; return 5;
        case '1': out[0]=VC; out[1]=B(-0.14f,0.36f,0.42f,e); return 2;
        case '3': out[0]=H; out[1]=M; out[2]=S; out[3]=D; return 4;
        case '4': out[0]=GH; out[1]=M; out[2]=D; return 3;
        case '6': out[0]=H; out[1]=M; out[2]=S; out[3]=G; out[4]=DB; return 5;
        case '7': out[0]=H; out[1]=D; return 2;
        case '8': out[0]=H; out[1]=M; out[2]=S; out[3]=G; out[4]=D; return 5;
        case '9': out[0]=H; out[1]=M; out[2]=S; out[3]=GH; out[4]=D; return 5;
        case '-': out[0]=M; return 1;
        case '_': out[0]=S; return 1;
        case '.': out[0]=B(0.f,-0.38f,0.24f,0.24f); return 1;
        case ':': out[0]=B(0.f,0.22f,0.22f,0.22f); out[1]=B(0.f,-0.22f,0.22f,0.22f); return 2;
        default: return 0;
    }
}

void Texte3D(NkDrawCallInstanced &lot, const char *txt, const NkVec3f &centre,
             float32 hLettre, const NkVec3f &coul, bool gauche = false) {
    const usize n = std::strlen(txt);
    if (n == 0) return;
    const float32 larg = hLettre * 0.64f;
    const float32 av   = hLettre * 0.84f;
    const float32 tot  = static_cast<float32>(n) * av - (av - larg);
    const float32 x0   = gauche ? (centre.x + larg * 0.5f)
                                : (centre.x - tot * 0.5f + larg * 0.5f);
    BarreSeg segs[6];
    for (usize i = 0; i < n; ++i) {
        if (txt[i] == ' ') continue;
        const int nb = GlypheBarres(txt[i], segs);
        const float32 xc = x0 + static_cast<float32>(i) * av;
        for (int b = 0; b < nb; ++b) {
            const NkMat4f m =
                NkMat4f::Translate({ xc + segs[b].cx * larg,
                                     centre.y + segs[b].cy * hLettre,
                                     centre.z }) *
                NkMat4f::Scale({ segs[b].wx * larg, segs[b].hy * hLettre, 0.005f });
            lot.transforms.PushBack(m);
            lot.tints.PushBack(coul);
            lot.aabb.Merge(NkAABB::Unit().Transformed(m));
        }
    }
}

} // namespace

int nkmain(const NkEntryState &) {
#if defined(_WIN32)
    WSADATA wsa{};
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif

    const char *cheminCapture = std::getenv("EXO8_CAPTURE");
    const char *cheminListe   = std::getenv("EXO8_LISTE");
    if (!cheminListe || !*cheminListe) cheminListe = "liste.txt";

    // 1) Ouverture du socket UDP non bloquant sur le port de balise (17778)
    //    et d'un socket d'emission pour simuler deux hotes actifs et un hote
    //    qui cesse d'emettre (verification de l'eviction par age > 3000 ms).
    SocketNat sockRx = OuvrirSocketReceptionBalises(kPortDecouverte);
    SocketNat sockTx = OuvrirSocketEmissionBalise();

    AnnuaireDecouverte annuaire;
    int64 horlogeMs = 1000;

    // T = 1000 ms : trois hotes emettent leur premiere balise UDP reelle
    EmettreBalise(sockTx, kPortDecouverte, "machine-a", 7777, false);
    EmettreBalise(sockTx, kPortDecouverte, "machine-b", 7779, false);
    NkChrono::SleepMilliseconds(5);
    annuaire.RecevoirBalisesNonBloquant(sockRx, 1000);

    // Un troisieme hote ("machine-fantome", port 7781) a emis a T = 500 ms puis s'est tu
    annuaire.EnregistrerOuRafraichir("machine-fantome", "192.168.1.99", 7781, 500, false);

    // T = 3600 ms : machine-a rafraichit sa balise ; machine-b a emis a 3350 ms
    // Note : comme les deux balises loopback viennent de 127.0.0.1 avec deux ports
    // de jeu distincts (7777 et 7779), le dedoublonnage garde les deux entrees
    // tout en fusionnant les repetitions de chaque hote.
    EmettreBalise(sockTx, kPortDecouverte, "machine-b", 7779, false);
    NkChrono::SleepMilliseconds(5);
    annuaire.RecevoirBalisesNonBloquant(sockRx, 3680);

    EmettreBalise(sockTx, kPortDecouverte, "machine-a", 7777, false);
    NkChrono::SleepMilliseconds(5);
    annuaire.RecevoirBalisesNonBloquant(sockRx, 3920);

    // T = 4100 ms : purge des silencieux -> machine-fantome (age = 3600 > 3000 ms) disparait !
    horlogeMs = 4100;
    annuaire.PurgerHotesSilencieux(horlogeMs);
    annuaire.ExporterListeTxt(cheminListe, horlogeMs);

    // Saisie manuelle de secours pre-remplie (modifiable en direct au clavier)
    char saisieSecours[32] = "192.168.1.42:7777";
    bool secoursConnecte = annuaire.AjouterAdresseManuelle(saisieSecours, horlogeMs);

    // 2) Fenetre NKWindow + session NKXR + rendu monoculaire propre (oeil 0)
    NkWindowConfig wcfg;
    wcfg.title = "Chapitre 15 - Exo 8 : Decouverte LAN & Saisie IP de secours";
    wcfg.width = 960;
    wcfg.height = 720;
    wcfg.centered = true;

    NkWindow fenetre(wcfg);
    if (!fenetre.IsValid()) {
        FermerSocket(sockTx);
        FermerSocket(sockRx);
        return 1;
    }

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
    od.name = "OeilGaucheExo8";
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
    rOeil->SetBackgroundColor({ 0.08f, 0.10f, 0.14f, 1.0f });

    NkXrSessionDesc xrDesc;
    xrDesc.window = &fenetre;
    xrDesc.simulator.poseFixed = true;
    xrDesc.simulator.position = { 0.0f, 1.65f, 0.0f };
    xrDesc.simulator.yawDegrees = 0.0f;
    xrDesc.simulator.pitchDegrees = -2.0f;
    NkXrSession *session = NkXrSession::Create(xrDesc);

    NkXrSwapchainDesc scDesc;
    scDesc.width = wcfg.width;
    scDesc.height = wcfg.height;
    scDesc.imageCount = 1;
    scDesc.eye = NkXrEye::NK_XR_EYE_LEFT;
    scDesc.name = "SwapExo8";
    NkXrSwapchain *swapchain = session->CreateSwapchain(scDesc);
    swapchain->SetImageNative(
        0, static_cast<uint64>(rMain->GetTextures()->GetRHIHandle(cibleOeil->GetColorResult()).id));

    bool enCours = true;
    NkEventSystem &events = NkEvents();
    events.AddEventCallback<NkWindowCloseEvent>([&](NkWindowCloseEvent *) { enCours = false; });
    events.AddEventCallback<NkKeyPressEvent>([&](NkKeyPressEvent *ev) {
        const NkKey k = ev->GetKey();
        if (k == NkKey::NK_ESCAPE) {
            session->RequestExit();
            return;
        }
        usize len = std::strlen(saisieSecours);
        if (k == NkKey::NK_BACK && len > 0) {
            saisieSecours[len - 1] = '\0';
        } else if (k == NkKey::NK_ENTER) {
            secoursConnecte = annuaire.AjouterAdresseManuelle(saisieSecours, horlogeMs);
        } else if (len + 1 < sizeof(saisieSecours)) {
            char ch = '\0';
            switch (k) {
                case NkKey::NK_NUM0: ch = '0'; break;
                case NkKey::NK_NUM1: ch = '1'; break;
                case NkKey::NK_NUM2: ch = '2'; break;
                case NkKey::NK_NUM3: ch = '3'; break;
                case NkKey::NK_NUM4: ch = '4'; break;
                case NkKey::NK_NUM5: ch = '5'; break;
                case NkKey::NK_NUM6: ch = '6'; break;
                case NkKey::NK_NUM7: ch = '7'; break;
                case NkKey::NK_NUM8: ch = '8'; break;
                case NkKey::NK_NUM9: ch = '9'; break;
                case NkKey::NK_PERIOD: ch = '.'; break;
                case NkKey::NK_SEMICOLON: ch = ':'; break;
                default: break;
            }
            if (ch != '\0') {
                saisieSecours[len] = ch;
                saisieSecours[len + 1] = '\0';
            }
        }
    });

    NkXrSpace stage(NkXrSpaceType::NK_XR_SPACE_STAGE);
    bool sessionActive = false;
    uint64 trame = 0;
    NkChrono chronoBalise;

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

        // Emission periodique 1 Hz et lecture non bloquante a chaque image
        if (chronoBalise.Elapsed().milliseconds >= static_cast<float64>(kIntervalleBaliseMs)) {
            (void)chronoBalise.Reset();
            horlogeMs += kIntervalleBaliseMs;
            EmettreBalise(sockTx, kPortDecouverte, "machine-a", kPortJeuDefaut, false);
            annuaire.RecevoirBalisesNonBloquant(sockRx, horlogeMs);
            annuaire.PurgerHotesSilencieux(horlogeMs);
        }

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
                lum.intensity = 2.3f;
                lum.castShadow = false;

                NkSceneContext sctx;
                sctx.camera = NkCamera3D(cd);
                sctx.lights.PushBack(lum);
                r3d->SetIBLStrength(0.55f);
                r3d->BeginScene(sctx);

                // Salle sobre
                Pave3D(r3d, meshes, { 0.f, 0.0f, -1.5f }, { 6.0f, 0.04f, 6.0f }, { 0.36f, 0.35f, 0.33f }, 0.9f);
                Pave3D(r3d, meshes, { 0.f, 3.0f, -1.5f }, { 6.0f, 0.04f, 6.0f }, { 0.78f, 0.78f, 0.76f }, 0.9f);
                Pave3D(r3d, meshes, { 0.f, 1.5f, -3.4f }, { 6.0f, 3.00f, 0.10f }, { 0.66f, 0.67f, 0.65f }, 0.8f);
                Pave3D(r3d, meshes, {-3.0f,1.5f, -1.5f }, { 0.10f, 3.00f, 6.0f }, { 0.62f, 0.64f, 0.66f }, 0.8f);
                Pave3D(r3d, meshes, { 3.0f,1.5f, -1.5f }, { 0.10f, 3.00f, 6.0f }, { 0.62f, 0.64f, 0.66f }, 0.8f);

                // Panneau 3D ancre au monde a 1,55 m (lettres >= 28 mm)
                const float32 zPan = -1.55f;
                Pave3D(r3d, meshes, { 0.f, 1.56f, zPan - 0.02f }, { 1.18f, 0.78f, 0.03f }, { 0.18f, 0.54f, 0.66f }, 0.35f);
                Pave3D(r3d, meshes, { 0.f, 1.56f, zPan },         { 1.12f, 0.72f, 0.02f }, { 0.07f, 0.09f, 0.14f }, 0.40f);

                // Bandeaux hotes LAN + encart de saisie manuelle IP:PORT de secours
                Pave3D(r3d, meshes, { 0.f, 1.84f, zPan + 0.012f }, { 1.04f, 0.08f, 0.01f }, { 0.12f, 0.24f, 0.34f }, 0.3f);
                Pave3D(r3d, meshes, { 0.f, 1.71f, zPan + 0.012f }, { 1.02f, 0.075f,0.01f }, { 0.11f, 0.22f, 0.18f }, 0.35f);
                Pave3D(r3d, meshes, { 0.f, 1.61f, zPan + 0.012f }, { 1.02f, 0.075f,0.01f }, { 0.11f, 0.22f, 0.18f }, 0.35f);

                // Zone de saisie manuelle de secours mise en evidence
                Pave3D(r3d, meshes, { 0.f, 1.38f, zPan + 0.012f }, { 1.04f, 0.21f, 0.01f }, { 0.16f, 0.14f, 0.10f }, 0.4f);
                Pave3D(r3d, meshes, {-0.14f,1.34f,zPan + 0.018f }, { 0.70f, 0.085f,0.01f }, { 0.04f, 0.06f, 0.10f }, 0.3f);
                Pave3D(r3d, meshes, { 0.37f,1.34f,zPan + 0.018f }, { 0.26f, 0.085f,0.01f },
                       secoursConnecte ? NkVec3f{ 0.18f, 0.78f, 0.44f } : NkVec3f{ 0.22f, 0.52f, 0.74f }, 0.3f);

                NkDrawCallInstanced lotTxt;
                lotTxt.mesh = meshes->GetCube();
                lotTxt.aabb = NkAABB::Empty();

                Texte3D(lotTxt, "DECOUVERTE LAN - PORT 17778", { 0.f, 1.84f, zPan + 0.022f },
                        0.032f, { 0.36f, 0.94f, 0.84f });
                Texte3D(lotTxt, "MACHINE-A  7777  180 MS", {-0.47f, 1.71f, zPan + 0.022f },
                        0.029f, { 0.88f, 0.98f, 0.90f }, true);
                Texte3D(lotTxt, "MACHINE-B  7779  420 MS", {-0.47f, 1.61f, zPan + 0.022f },
                        0.029f, { 0.88f, 0.98f, 0.90f }, true);

                Texte3D(lotTxt, "SAISIE IP DE SECOURS :", {-0.48f, 1.44f, zPan + 0.022f },
                        0.028f, { 0.98f, 0.82f, 0.28f }, true);

                char champCurseur[40]{};
                std::snprintf(champCurseur, sizeof(champCurseur), "%s_", saisieSecours);
                Texte3D(lotTxt, champCurseur, {-0.46f, 1.34f, zPan + 0.026f },
                        0.030f, { 0.96f, 0.98f, 1.00f }, true);
                Texte3D(lotTxt, secoursConnecte ? "ACTIF" : "JOINDRE",
                        { 0.37f, 1.34f, zPan + 0.026f },
                        0.028f, { 0.05f, 0.10f, 0.08f });

                if (!lotTxt.transforms.Empty()) r3d->SubmitInstanced(lotTxt);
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
