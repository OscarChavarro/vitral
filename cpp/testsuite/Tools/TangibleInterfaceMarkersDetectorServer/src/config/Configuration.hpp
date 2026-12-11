#ifndef __CONFIGURATION__
#define __CONFIGURATION__

#include "vision/MarkerTracker.hpp"
#include "webservice/WebServiceServer.hpp"

class TangibleInterfaceServerOptions;
class MarkersModel;

class Configuration {
public:
    explicit Configuration(const TangibleInterfaceServerOptions& opts);

    MarkerTrackerConfig getMarkerTrackerConfig() const;
    WebServiceConfig getWebServiceConfig() const;
    bool loadMarkerGroups(MarkersModel* model) const;

private:
    const TangibleInterfaceServerOptions& opts;
};

#endif
