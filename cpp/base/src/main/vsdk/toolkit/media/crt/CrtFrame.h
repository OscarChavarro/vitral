#ifndef __CRT_FRAME__
#define __CRT_FRAME__

#include "java/util/ArrayList.h"

#include "vsdk/toolkit/media/crt/BeamDraw.h"
#include "vsdk/toolkit/media/crt/CrtBeamParameters.h"
#include "vsdk/toolkit/media/crt/CrtComposeParameters.h"
#include "vsdk/toolkit/media/crt/CrtDecayParameters.h"

/**
Everything a renderer needs for one frame, prepared by `CrtDisplay`: the
parameters of the three passes, the strokes traced by the beam and the shape
of the face. `getBeam` holds the parameters common to every draw; the time
window of each one comes from its `BeamDraw`.
*/
class CrtFrame {
  private:
    CrtDecayParameters decay;
    CrtBeamParameters beam;
    CrtComposeParameters compose;
    java::ArrayList<BeamDraw> draws;
    bool squareFace;
    bool plain;

  public:
    CrtFrame() : squareFace(false), plain(false) {}

    CrtDecayParameters &getDecay() { return decay; }
    const CrtDecayParameters &getDecay() const { return decay; }
    CrtBeamParameters &getBeam() { return beam; }
    const CrtBeamParameters &getBeam() const { return beam; }
    CrtComposeParameters &getCompose() { return compose; }
    const CrtComposeParameters &getCompose() const { return compose; }
    java::ArrayList<BeamDraw> &getDraws() { return draws; }
    const java::ArrayList<BeamDraw> &getDraws() const { return draws; }
    bool isSquareFace() const { return squareFace; }
    void setSquareFace(bool value) { squareFace = value; }
    /** Without the optics of the tube */
    bool isPlain() const { return plain; }
    void setPlain(bool value) { plain = value; }
};

#endif
