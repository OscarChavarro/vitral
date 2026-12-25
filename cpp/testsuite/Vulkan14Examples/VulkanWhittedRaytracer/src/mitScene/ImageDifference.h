#ifndef __IMAGE_DIFFERENCE__
#define __IMAGE_DIFFERENCE__

class RGBImageUncompressed;

/** How much two images of the same size differ, over all their channels */
class ImageDifference {
  private:
    static const int AMPLIFICATION = 16;

    int maximum;
    double meanAbsolute;
    double rootMeanSquare;
    double fractionOver1;
    double fractionOver8;

  public:
    ImageDifference(const RGBImageUncompressed &expected, const RGBImageUncompressed &actual);

    /** Largest difference of a channel, of 255 */
    int getMaximum() const;
    double getMeanAbsolute() const;
    double getRootMeanSquare() const;
    /** In decibels; infinite for equal images */
    double getPeakSignalToNoiseRatio() const;
    /** Fraction of the pixels with a channel that differs in more than 1 */
    double getFractionOver1() const;
    /** Fraction of the pixels with a channel that differs in more than 8 */
    double getFractionOver8() const;

    /** Absolute differences times AMPLIFICATION */
    static void createImage(const RGBImageUncompressed &expected,
        const RGBImageUncompressed &actual, RGBImageUncompressed &outDifference);
};

#endif
