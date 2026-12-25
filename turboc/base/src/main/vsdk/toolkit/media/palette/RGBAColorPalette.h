#ifndef __RGBA_COLOR_PALETTE__
#define __RGBA_COLOR_PALETTE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/media/MediaEntity.h"
class ColorRgba;

/**
This class represents an RGBA color palette, as an indexed set of colors.
evalLinear with no explicit positions interpolates uniformly across stops.
addColorAt / evalLinear with positions stored supports non-uniform stops.
*/
class RGBAColorPalette : public MediaEntity {

  protected:
    /// OWN: elements deleted in the destructor and in `init`, and in `setColorAt` when they are
    /// replaced.
    ArrayList<ColorRgba*> colors;
    ArrayList<double>     positions; // empty = uniform spacing

  public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    RGBAColorPalette();
    virtual ~RGBAColorPalette();

    void init(int size);

    int size() const;
    BOOLEAN hasPositions() const;

    /// OWN (return): new object; the caller deletes it.
    ColorRgba* getColorAt(int i) const;
    double     getPositionAt(int i) const;

    virtual void setColorAt(int i, const ColorRgba& c);
    virtual void setColorAt(int i, double r, double g, double b, double a);

    virtual void addColor(const ColorRgba& c);
    virtual void addColor(double r, double g, double b, double a);
    virtual void addColorAt(double position, const ColorRgba& c);

    /// OWN (return): new object; the caller deletes it.
    ColorRgba* evalNearest(double t) const;
    /// OWN (return): new object; the caller deletes it.
    ColorRgba* evalLinear(double t) const;
private:
    // Not copyable: declared and not defined
    RGBAColorPalette(const RGBAColorPalette&);
    RGBAColorPalette& operator=(const RGBAColorPalette&);
};

#endif
