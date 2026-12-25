#ifndef __CRT_FRAME__
#define __CRT_FRAME__

#include "java/util/ArrayList.h"

#include "calligraphic/BeamDraw.h"
#include "render/PushConstantBeam.h"
#include "render/PushConstantCompose.h"
#include "render/PushConstantDecay.h"

/**
Everything the renderer needs for one frame, prepared by `CrtSimulation`:
the parameters of the three passes and the strokes traced by the beam.
`beam` holds the parameters common to every draw; the time window of each
one comes from its `BeamDraw`.
*/
class CrtFrame {
  public:
    PushConstantDecay decay;
    PushConstantBeam beam;
    PushConstantCompose compose;
    java::ArrayList<BeamDraw> draws;
};

#endif
