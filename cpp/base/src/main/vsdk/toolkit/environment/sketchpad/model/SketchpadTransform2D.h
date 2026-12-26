#ifndef __SKETCHPAD_TRANSFORM_2_D__
#define __SKETCHPAD_TRANSFORM_2_D__

/**
Similarity of the plane (scale, rotation and translation) with the form of
the thesis: `x' = a x + b y + cx`, `y' = -b x + a y + cy`, where `a` and `b` are the
cosine and the sine of the angle by the scale.
*/
class SketchpadTransform2D {
  private:
    double scaledCosine;
    double scaledSine;
    double translationX;
    double translationY;

  public:
    SketchpadTransform2D() : scaledCosine(1.0), scaledSine(0.0), translationX(0.0), translationY(0.0) {}
    SketchpadTransform2D(double inScaledCosine, double inScaledSine, double inTranslationX, double inTranslationY)
        : scaledCosine(inScaledCosine), scaledSine(inScaledSine), translationX(inTranslationX),
          translationY(inTranslationY)
    {
    }

    double transformX(double x, double y) const { return scaledCosine * x + scaledSine * y + translationX; }
    double transformY(double x, double y) const { return -scaledSine * x + scaledCosine * y + translationY; }
    double getScaledCosine() const { return scaledCosine; }
    double getScaledSine() const { return scaledSine; }
    double getTranslationX() const { return translationX; }
    double getTranslationY() const { return translationY; }
    double getScaleSquared() const { return scaledCosine * scaledCosine + scaledSine * scaledSine; }

    /**
    @return the transformation that applies `inner` and then this one
    */
    SketchpadTransform2D compose(const SketchpadTransform2D &inner) const
    {
        return SketchpadTransform2D(scaledCosine * inner.scaledCosine - scaledSine * inner.scaledSine,
            scaledCosine * inner.scaledSine + scaledSine * inner.scaledCosine,
            transformX(inner.translationX, inner.translationY), transformY(inner.translationX, inner.translationY));
    }

    /**
    @return the inverse; the scale must not be 0
    */
    SketchpadTransform2D inverse() const
    {
        const double s = getScaleSquared();
        const double ia = scaledCosine / s;
        const double ib = -scaledSine / s;
        return SketchpadTransform2D(ia, ib, -(ia * translationX + ib * translationY),
            ib * translationX - ia * translationY);
    }
};

#endif
