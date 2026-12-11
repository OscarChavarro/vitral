#ifndef __TANGIBLE_INTERFACE_MARKERS_CREATOR__
#define __TANGIBLE_INTERFACE_MARKERS_CREATOR__

#include "model/MarkersModel.h"
#include "render/CairoPdfPageRenderer.h"
#include "options/TangibleInterfaceMarkersCreatorOptions.h"
class TangibleInterfaceMarkersCreator {
  public:
    explicit TangibleInterfaceMarkersCreator(const TangibleInterfaceMarkersCreatorOptions& options);
    ~TangibleInterfaceMarkersCreator();

    bool init();
    void process();
    void exportPdf();

  private:
    const TangibleInterfaceMarkersCreatorOptions& options;
    MarkersModel model;
    CairoPdfPageRenderer* pageRenderer;
};

#endif
