#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgba.h"
#include "vsdk/toolkit/media/palette/RGBAColorPalette.h"
RGBAColorPalette::RGBAColorPalette() {
    init(0);
}

RGBAColorPalette::~RGBAColorPalette() {
    for (long int i = 0; i < colors.size(); i++) {
        if (colors.get(i) != nullptr) {
            delete colors.get(i);
            colors.get(i) = nullptr;
        }
    }
    colors.clear();
    positions.clear();
}

void RGBAColorPalette::init(int size) {
    for (long int i = 0; i < colors.size(); i++) {
        if (colors.get(i) != nullptr) {
            delete colors.get(i);
            colors.get(i) = nullptr;
        }
    }
    colors.clear();
    positions.clear();

    for (int i = 0; i < size; i++) {
        colors.add(new ColorRgba(0.0, 0.0, 0.0, 0.0));
    }
}

int RGBAColorPalette::size() const {
    return (int)colors.size();
}

bool RGBAColorPalette::hasPositions() const {
    return positions.size() > 0;
}

ColorRgba* RGBAColorPalette::getColorAt(int i) const {
    if (i < 0 || i >= (int)colors.size()) {
        return nullptr;
    }
    if (colors.get(i) != nullptr) {
        return new ColorRgba(*colors.get(i));
    }
    return nullptr;
}

double RGBAColorPalette::getPositionAt(int i) const {
    if (i < 0 || i >= (int)positions.size()) {
        return 0.0;
    }
    return positions.get(i);
}

void RGBAColorPalette::setColorAt(int i, const ColorRgba& c) {
    if (i < 0 || i >= (int)colors.size()) {
        return;
    }
    if (colors.get(i) != nullptr) {
        delete colors.get(i);
    }
    colors.get(i) = new ColorRgba(c);
}

void RGBAColorPalette::setColorAt(int i, double r, double g, double b, double a) {
    if (i < 0 || i >= (int)colors.size()) {
        return;
    }
    if (colors.get(i) != nullptr) {
        delete colors.get(i);
    }
    /// OWN: handed to list `colors`; deleted in the destructor, or when it is replaced.
    ColorRgba* nc = new ColorRgba(r, g, b, a);
    colors.get(i) = nc;
}

void RGBAColorPalette::addColor(const ColorRgba& c) {
    colors.add(new ColorRgba(c));
}

void RGBAColorPalette::addColor(double r, double g, double b, double a) {
    /// OWN: handed to list `colors`.
    ColorRgba* nc = new ColorRgba(r, g, b, a);
    colors.add(nc);
}

void RGBAColorPalette::addColorAt(double position, const ColorRgba& c) {
    colors.add(new ColorRgba(c));
    positions.add(position);
}

ColorRgba* RGBAColorPalette::evalNearest(double t) const {
    if (t < 0.0) t = 0.0;
    if (t > 1.0) t = 1.0;

    int N = (int)colors.size();
    if (N == 0) {
        return new ColorRgba();
    }
    int i = (int)(t * ((double)N));

    if (i < 0) i = 0;
    if (i >= N) i = N - 1;

    if (colors.get(i) != nullptr) {
        return new ColorRgba(*colors.get(i));
    }
    /// OWN: returned to the caller.
    ColorRgba* zero = new ColorRgba(0.0, 0.0, 0.0, 0.0);
    return zero;
}

ColorRgba* RGBAColorPalette::evalLinear(double t) const {
    if (t < 0.0) t = 0.0;
    if (t > 1.0) t = 1.0;

    if (colors.size() == 0) {
        return new ColorRgba();
    }
    if (colors.size() == 1) {
        return getColorAt(0);
    }

    // Position-aware path: exact span-boundary interpolation.
    // Zero-width pairs (a == b) mark discontinuities and are skipped to
    // avoid division by zero; the preceding non-zero pair already handles t==a.
    if (positions.size() > 0 && positions.size() == colors.size()) {
        int N = (int)colors.size() - 1;
        for (int i = 0; i < N; i++) {
            double a = positions.get(i);
            double b = positions.get(i + 1);
            if (a == b) continue;
            if (t >= a && t <= b) {
                double frac = (t - a) / (b - a);
                /// BORROW: element of `colors`; valid in this function; never deleted here.
                ColorRgba* caRef = colors.get(i);
                /// BORROW: element of `colors`; valid in this function; never deleted here.
                ColorRgba* cbRef = colors.get(i + 1);
                /// OWN: returned to the caller.
                ColorRgba* result = new ColorRgba(
                    caRef->getR() + frac * (cbRef->getR() - caRef->getR()),
                    caRef->getG() + frac * (cbRef->getG() - caRef->getG()),
                    caRef->getB() + frac * (cbRef->getB() - caRef->getB()),
                    caRef->getA() + frac * (cbRef->getA() - caRef->getA()));
                return result;
            }
        }
        /// OWN: returned to the caller.
        ColorRgba* zero = new ColorRgba(0.0, 0.0, 0.0, 0.0);
        return zero;
    }

    // Uniform-spacing path (analogous to RGBColorPalette::evalLinear)
    int N = (int)colors.size() - 1;
    int inf = (int)(t * ((double)N));
    int sup = inf + 1;

    double delta = 1.0 / ((double)N);
    double r = t - inf * delta;
    double p = r / delta;

    if (inf < 0) inf = 0;
    if (inf > N) inf = N;
    if (sup < 0) sup = 0;
    if (sup > N) sup = N;

    /// BORROW: element of `colors`; valid in this function; never deleted here.
    ColorRgba* aRef = colors.get(inf);
    /// BORROW: element of `colors`; valid in this function; never deleted here.
    ColorRgba* bRef = colors.get(sup);

    /// OWN: returned to the caller.
    ColorRgba* result = new ColorRgba(
        aRef->getR() + (bRef->getR() - aRef->getR()) * p,
        aRef->getG() + (bRef->getG() - aRef->getG()) * p,
        aRef->getB() + (bRef->getB() - aRef->getB()) * p,
        aRef->getA() + (bRef->getA() - aRef->getA()) * p);
    return result;
}
