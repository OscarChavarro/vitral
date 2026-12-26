#ifndef __CRT_FACE__
#define __CRT_FACE__

/**
Place of the tube face in a window, in pixels, and the map between the
points of the window and the calligraphic coordinates of the phosphor
(-1..1, y up), through the curved face plate.

Points of the window are continuous coordinates from its top left corner:
the center of the pixel (i, j) is (i + 0.5, j + 0.5).

The face plate is that of `crtCompose.frag`: a change in one of them is a
change in both.
*/
class CrtFace {
  private:
    /** Part of the phosphor seen beyond the border of the face, as a scale */
    static constexpr double OVERSCAN = 1.03;

    int x;
    int y;
    int width;
    int height;
    double curvature;
    bool plain;

  public:
    /**
    A face that fills the window, or the largest square in its center.
    It is plain (flat) until `setCurvature`.
    */
    CrtFace(int windowWidth, int windowHeight, bool square);

    int getX() const { return x; }
    int getY() const { return y; }
    int getWidth() const { return width; }
    int getHeight() const { return height; }
    double getAspectRatio() const;

    /** A face plate with this curvature (0: only the overscan) */
    void setCurvature(double value);

    /** @return false when the point is outside the phosphor; the coordinates
    are given also then */
    bool windowToCalligraphic(
        double windowX, double windowY, double &outX, double &outY) const;
    /** The inverse: where the viewer sees a point of the phosphor */
    void calligraphicToWindow(
        double x, double y, double &outWindowX, double &outWindowY) const;
};

#endif
