#ifndef __INTERACTIVE_MARKERS__
#define __INTERACTIVE_MARKERS__

class MarkersModel;
class MarkerTracker;
class WindowSystemOptions;

class InteractiveMarkers {
public:
    explicit InteractiveMarkers(MarkersModel* model, MarkerTracker* tracker);

    int run(const WindowSystemOptions& windowOptions);

private:
    MarkersModel* model;
    MarkerTracker* tracker;
};

#endif
