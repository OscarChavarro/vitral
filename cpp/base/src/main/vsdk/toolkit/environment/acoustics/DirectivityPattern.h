#ifndef __DIRECTIVITY_PATTERN__
#define __DIRECTIVITY_PATTERN__

/**
How much of the pressure a source gives, or a receiver takes, in each direction
around its front.
Immutable.
*/
class DirectivityPattern final {
  private:
    /// Of the pressure: what does not change with the direction. The rest follows the cosine
    double constantPart;

    explicit DirectivityPattern(double constantPart): constantPart(constantPart) {}

  public:
    /** The same in all directions */
    DirectivityPattern(): constantPart(1) {}
    /** All of the pressure at the front, half of it at the sides, and nothing at the back */
    static DirectivityPattern cardioid() { return DirectivityPattern(0.5); }

    /** @param cosine of the angle from the front to the direction */
    double getGain(double cosine) const { return constantPart + (1 - constantPart)*cosine; }
};

#endif
