#include "NKXR/NKXR.h"
#include "NKXR/Backend/NkXrSimulatorBackend.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace nkentseu;
using namespace nkentseu::xr;

int main(int argc, char **argv) {
    NkXrBackendType requestedBackend = NkXrBackendType::NK_XR_BACKEND_SIMULATOR;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--openxr") == 0) {
            requestedBackend = NkXrBackendType::NK_XR_BACKEND_OPENXR;
        }
    }

    NkXrSessionDesc desc;
    desc.window = nullptr; // session sans fenetre
    desc.backend = requestedBackend;

    NkXrSession *session = NkXrSession::Create(desc);
    if (session == nullptr && requestedBackend == NkXrBackendType::NK_XR_BACKEND_OPENXR) {
        // Repli propre vers le simulateur si aucun runtime OpenXR n'est present
        desc.backend = NkXrBackendType::NK_XR_BACKEND_SIMULATOR;
        session = NkXrSession::Create(desc);
    }
    if (session == nullptr) {
        std::fprintf(stderr, "Echec creation session NKXR\n");
        return 1;
    }

    // Pose scriptee via la variable d'environnement NK_XR_SIM_POSE="yaw,pitch,x,y,z"
    // Si non definie, on applique la pose scriptee par defaut : x=0.0, y=1.70, z=0.0
    NkXrSwapchainDesc scDesc;
    scDesc.width = 640u;
    scDesc.height = 720u;
    scDesc.imageCount = 2u;
    NkXrSwapchain *swapchain = session->CreateSwapchain(scDesc);
    if (swapchain == nullptr) {
        NkXrSession::Destroy(session);
        return 2;
    }

    if (!session->Begin()) {
        session->DestroySwapchain(swapchain);
        NkXrSession::Destroy(session);
        return 3;
    }

    NkXrSpace stage(NkXrSpaceType::NK_XR_SPACE_STAGE);

    for (int trame = 0; trame < 10; ++trame) {
        NkXrFrameState frameState{};
        if (!session->WaitFrame(frameState)) {
            break;
        }
        if (!session->BeginFrame()) {
            break;
        }

        NkXrView views[NK_XR_EYE_COUNT];
        session->LocateViews(stage, frameState.predictedDisplayTime, views);

        uint32 imageIndex = 0u;
        swapchain->AcquireImage(imageIndex);
        swapchain->ReleaseImage();

        NkXrLayerProjection layer;
        layer.views[0].swapchain = swapchain;
        layer.views[1].swapchain = swapchain;

        NkXrFrameEndInfo endInfo;
        endInfo.displayTime = frameState.predictedDisplayTime;
        endInfo.projection = &layer;
        session->EndFrame(endInfo);

        const long long instantMs = static_cast<long long>(frameState.predictedDisplayTime / 1000000);
        const long long xMilli = static_cast<long long>(views[0].position.x * 1000.0f);
        const long long yMilli = static_cast<long long>(views[0].position.y * 1000.0f);

        std::printf("trame : %d, instant : %lld, image : %u, x : %lld, y : %lld\n",
                    trame, instantMs, imageIndex, xMilli, yMilli);
    }

    session->RequestExit();
    session->End();
    session->DestroySwapchain(swapchain);
    NkXrSession::Destroy(session);
    return 0;
}
