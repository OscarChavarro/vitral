#ifndef __BEAM_SEGMENT__
#define __BEAM_SEGMENT__

/**
One stroke of the electron beam in a display file, as the vertex input of
`beamDeposit.vert` (one instance per segment, 32 bytes):

- end points in calligraphic coordinates (`Calligraphic2DBuffer`: -1..1,
  y up),
- `startTime` / `endTime`: simulated seconds, from the start of a pass over the display
  file, when the beam leaves the first end point and reaches the second,
- `intensity`: beam current (z axis modulation), 0 blanks the segment,
- `dwell`: seconds the beam rests on the first end point before moving
  (after a blanked jump the deflection amplifiers settle there), so the
  interval `[startTime - dwell, startTime]` also lights that point.
*/
class BeamSegment {
  public:
    float startX;
    float startY;
    float endX;
    float endY;
    float startTime;
    float endTime;
    float intensity;
    float dwell;

    BeamSegment()
        : startX(0.0f), startY(0.0f), endX(0.0f), endY(0.0f), startTime(0.0f), endTime(0.0f),
          intensity(0.0f), dwell(0.0f)
    {
    }
};

#endif
