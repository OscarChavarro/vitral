#ifndef __TANGIBLE_INTERFACE_LABELS_CREATOR__
#define __TANGIBLE_INTERFACE_LABELS_CREATOR__

#include "model/LabelsModel.h"
#include "render/CairoPdfPageRenderer.h"
#include "options/TangibleInterfaceLabelsCreatorOptions.h"
class TangibleInterfaceLabelsCreator {
  public:
    explicit TangibleInterfaceLabelsCreator(const TangibleInterfaceLabelsCreatorOptions& options);
    ~TangibleInterfaceLabelsCreator();

    bool init();
    void process();
    void exportPdf();

  private:
    const TangibleInterfaceLabelsCreatorOptions& options;
    LabelsModel model;
    CairoPdfPageRenderer* pageRenderer;
};

#endif
