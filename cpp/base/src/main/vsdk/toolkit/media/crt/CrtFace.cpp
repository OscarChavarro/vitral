#include "java/lang/Math.h"

#include "vsdk/toolkit/media/crt/CrtFace.h"

static const int NEWTON_STEPS = 12;

CrtFace::CrtFace(int windowWidth, int windowHeight, bool square)
    : x(0), y(0), width(java::Math::max(windowWidth, 1)),
      height(java::Math::max(windowHeight, 1)), curvature(0.0), plain(true)
{
    if (square) {
        const int side = java::Math::min(width, height);
        x = (width - side) / 2;
        y = (height - side) / 2;
        width = side;
        height = side;
    }
}

double
CrtFace::getAspectRatio() const
{
    return static_cast<double>(width) / static_cast<double>(height);
}

void
CrtFace::setCurvature(double value)
{
    curvature = value;
    plain = false;
}

bool
CrtFace::windowToCalligraphic(
    double windowX, double windowY, double &outX, double &outY) const
{
    double qx = (windowX - x) / width * 2.0 - 1.0;
    double qy = (windowY - y) / height * 2.0 - 1.0;
    if (!plain) {
        const double aspect = getAspectRatio();
        const double r2 =
            (qx * qx * aspect * aspect + qy * qy) / (aspect * aspect + 1.0);
        const double scale = (1.0 + curvature * r2) * OVERSCAN;
        qx *= scale;
        qy *= scale;
    }
    outX = qx;
    outY = -qy;
    return java::Math::abs(qx) <= 1.0 && java::Math::abs(qy) <= 1.0;
}

void
CrtFace::calligraphicToWindow(
    double inX, double inY, double &outWindowX, double &outWindowY) const
{
    double scale = 1.0;
    if (!plain) {
        // The point of the window is scale * (inX, -inY), with
        // scale * (1 + curvature * scale^2 * r2) * OVERSCAN = 1
        const double aspect = getAspectRatio();
        const double r2 =
            (inX * inX * aspect * aspect + inY * inY) / (aspect * aspect + 1.0);
        scale = 1.0 / OVERSCAN;
        for (int i = 0; i < NEWTON_STEPS; i++) {
            const double k = curvature * scale * scale * r2;
            scale -= (scale * (1.0 + k) - 1.0 / OVERSCAN) / (1.0 + 3.0 * k);
        }
    }
    outWindowX = x + (inX * scale + 1.0) * 0.5 * width;
    outWindowY = y + (1.0 - inY * scale) * 0.5 * height;
}
