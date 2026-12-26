#ifndef __CRT_OUTPUT__
#define __CRT_OUTPUT__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadDisplayOutput.h"
#include "vsdk/toolkit/media/crt/BeamLine.h"

class CrtDisplay;

/**
Gives the display file to the simulated CRT. The moving parts go apart, so
that they are traced more often and the rest of the picture does not begin
again. On the storage tube they are not stored.
*/
class CrtOutput : public SketchpadDisplayOutput {
  private:
    CrtDisplay &display;
    SketchpadOutputCapabilities capabilities;
    // The still part that the display has
    java::ArrayList<BeamLine> picture;

    static bool isSame(const BeamLine &a, const BeamLine &b);

  public:
    explicit CrtOutput(CrtDisplay &inDisplay);

    const SketchpadOutputCapabilities &getCapabilities() const override { return capabilities; }
    void present(const SketchpadDisplayFile &file, const SketchpadDisplayChange &change) override;
};

#endif
