#ifndef __BEAM_ORDER__
#define __BEAM_ORDER__

/**
Order in which the beam traces the strokes of a pass:

- `GREEDY`: nearest stroke next, following shared end points and reversing
  strokes; the blanked jumps are few and short.
- `GIVEN`: the order and the direction of the program.
- `INTERLACED`: one of every `INTERLACE_STEP` strokes in the given order,
  then the ones after them, and so on. The whole face is refreshed several
  times in a pass, each time with a part of the picture: less flicker.
- `TWINKLE`: random order, the same one in every pass. The flicker of a long
  picture is spread over the face.
*/
class BeamOrder {
  public:
    enum Value { GREEDY = 0, GIVEN = 1, INTERLACED = 2, TWINKLE = 3 };

    static const int INTERLACE_STEP = 8;
};

#endif
