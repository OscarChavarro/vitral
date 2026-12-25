#ifndef __BEAM_LINE__
#define __BEAM_LINE__

/**
A line to be drawn by the beam, before scheduling: end points in
calligraphic coordinates (-1..1, y up) and the beam intensity.
*/
class BeamLine {
  public:
    double startX;
    double startY;
    double endX;
    double endY;
    float intensity;

    BeamLine() : startX(0.0), startY(0.0), endX(0.0), endY(0.0), intensity(1.0f) {}

    BeamLine(double inX0, double inY0, double inX1, double inY1, float inIntensity)
        : startX(inX0), startY(inY0), endX(inX1), endY(inY1), intensity(inIntensity)
    {
    }
};

#endif
