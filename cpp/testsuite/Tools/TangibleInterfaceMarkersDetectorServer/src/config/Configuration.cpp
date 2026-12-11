#include <cstdio>

#include "java/util/ArrayList.txx"
#include "config/Configuration.hpp"
#include "io/MarkerGroupPersistence.hpp"
#include "model/MarkersModel.hpp"
#include <dirent.h>
#include "options/TangibleInterfaceServerOptions.hpp"

Configuration::Configuration(const TangibleInterfaceServerOptions& opts) : opts(opts) {}

MarkerTrackerConfig Configuration::getMarkerTrackerConfig() const {
    MarkerTrackerConfig cfg;
    cfg.cameraIndex = opts.getCameraIndex();
    cfg.markerSize = opts.getMarkerSize();
    cfg.calibFile = opts.getCalibFile();
    cfg.decisionMarginThreshold = opts.getDecisionMarginThreshold();
    cfg.viewAngleCosThreshold = opts.getViewAngleCosThreshold();
    cfg.debugMode = opts.isDebugMode();
    cfg.debugDir = opts.getDebugDir();
    return cfg;
}

WebServiceConfig Configuration::getWebServiceConfig() const {
    WebServiceConfig cfg;
    cfg.port = opts.getPort();
    cfg.streamHz = opts.getStreamHz();
    cfg.path = "/v1/values";
    return cfg;
}

bool Configuration::loadMarkerGroups(MarkersModel* model) const {
    if (model == nullptr) return false;
    DIR* dir = opendir("../../../../etc/markerGroups");
    if (!dir) {
        std::fprintf(stderr, "[config] marker groups dir not found: ../../../../etc/markerGroups\n");
        return false;
    }

    MarkerGroupPersistence persistence;
    bool anyLoaded = false;

    for (;;) {
        dirent* entry = readdir(dir);
        if (!entry) break;
        java::String fileName(entry->d_name);
        if (fileName.equals(".") || fileName.equals("..")) continue;
        if (fileName.length() < 6 || fileName.lastIndexOf(".json") != fileName.length() - 5) continue;

        java::String path = java::String("../../../../etc/markerGroups/") + fileName;
        MarkerGroup group;
        if (!persistence.readFromJsonFile(path, &group)) {
            std::fprintf(stderr, "[config] could not read marker group: %s\n", path.c_str());
            continue;
        }
        model->addMarkerGroup(group);
        anyLoaded = true;
    }

    closedir(dir);
    if (!anyLoaded) {
        std::fprintf(stderr, "[config] no marker groups loaded from ../../../../etc/markerGroups\n");
    }
    return anyLoaded;
}
