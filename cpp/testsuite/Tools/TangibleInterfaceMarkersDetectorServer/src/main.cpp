#include <cstdio>
#include <cstdlib>

#include "java/util/ArrayList.txx"
#include "java/util/concurrent/Executors.h"
#include "InteractiveMarkers.hpp"
#include "config/Configuration.hpp"
#include "model/CleanerConsumer.hpp"
#include "model/MarkerEventBus.hpp"
#include "model/MarkersModel.hpp"
#include "vision/MarkerTracker.hpp"
#include "webservice/WebServiceServer.hpp"
#include <pthread.h>
#include <signal.h>
#include <unistd.h>
#include <opencv2/videoio.hpp>
#include "options/TangibleInterfaceServerOptions.hpp"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/WindowSystemOptions.h"

void
listCameras() {
    std::printf("Available cameras:\n");
    int found = 0;
    int consecutive_fails = 0;
    for (int i = 0; i < 32 && consecutive_fails < 3; ++i) {
        cv::VideoCapture cap(i);
        if (cap.isOpened()) {
            std::printf("  [%d] Camera\n", i);
            found++;
            consecutive_fails = 0;
            cap.release();
        } else {
            consecutive_fails++;
        }
    }
    if (found == 0) {
        std::printf("  (no cameras found)\n");
    }
}
void*
webServiceThreadEntry(void* arg) {
    WebServiceServer* webService = static_cast<WebServiceServer*>(arg);
    webService->start();
    return NULL;
}

pthread_t
startWebServiceThread(WebServiceServer& webService) {
    pthread_t thread;
    if (pthread_create(&thread, NULL, webServiceThreadEntry, &webService) != 0) {
        std::fprintf(stderr, "[main] failed to create web service thread\n");
        return 0;
    }
    return thread;
}

void
stopWebServiceThread(pthread_t thread, WebServiceServer& webService) {
    webService.requestStop();
    pthread_join(thread, NULL);
}

int
runPreviewMode(MarkersModel& model, MarkerTracker& markerTracker, WebServiceServer& webService,
               const WindowSystemOptions& windowOptions) {
    std::printf("[main] preview mode enabled\n");

    pthread_t webServiceThread = startWebServiceThread(webService);
    if (webServiceThread == 0) {
        return 1;
    }

    InteractiveMarkers interactive(&model, &markerTracker);
    int result = interactive.run(windowOptions);

    model.setRunning(false);
    usleep(200000);
    stopWebServiceThread(webServiceThread, webService);
    return result;
}

int
runNormalMode(WebServiceServer& webService) {
    return webService.start() ? 0 : 1;
}

int
main(int argc, char** argv) {
    signal(SIGPIPE, SIG_IGN);

    TangibleInterfaceServerOptions opts;
    CommandLineParser parser("tangibleInterfaceServer", "[options]");
    opts.configure(parser);
    const CommandLineParseResult parseResult = parser.parse(argc, argv);
    int exitCode = 0;
    if (CommandLineParser::reportOutcome(parser, parseResult, &exitCode)) {
        return exitCode;
    }
    if (opts.isListCamerasRequested()) {
        listCameras();
        return 0;
    }
    if (opts.hasWindowOptionsWithoutPreview()) {
        Logger::reportMessage("tangibleInterfaceServer", Logger::WARNING, "main",
            "the window system options apply only to the --preview window, ignored");
    }

    Configuration config(opts);

    MarkerTrackerConfig markerCfg = config.getMarkerTrackerConfig();
    WebServiceConfig webCfg = config.getWebServiceConfig();

    MarkersModel* model = new MarkersModel();
    model->setRunning(true);
    config.loadMarkerGroups(model);
    model->initializeTestsFromFirstMarkerGroup();

    MarkerEventBus bus;
    MarkerTracker markerTracker(markerCfg, model, &bus);
    WebServiceServer webService(webCfg, &bus);

    java::ExecutorService* executorService = java::Executors::newFixedThreadPool(1);
    CleanerConsumer* cleaner = new CleanerConsumer(&bus);
    java::Future<java::Void*> cleanerFuture = executorService->submit(cleaner);

    model->setMarkerTracker(&markerTracker);

    int result = 0;
    if (opts.isPreviewMode()) {
        result = runPreviewMode(*model, markerTracker, webService, opts.getWindowOptions());
    } else {
        if (!markerTracker.start()) {
            std::fprintf(stderr, "[main] failed to start marker tracker\n");
            result = 1;
        } else {
            result = runNormalMode(webService);
            markerTracker.stop();
        }
    }

    cleaner->stop();
    executorService->shutdownNow();
    delete executorService;
    delete model;
    return result;
}
