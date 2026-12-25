#include <cmath>
#include <cstdlib>

#include "java/lang/Double.h"

#include "mitScene/ImageDifference.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"

static void
subtractPixels(const RGBImageUncompressed &a, const RGBImageUncompressed &b, int x, int y,
    int outDifference[3])
{
    RGBPixel p;
    RGBPixel q;
    a.getPixelRgb(x, y, &p);
    b.getPixelRgb(x, y, &q);
    outDifference[0] = std::abs(static_cast<unsigned char>(p.getR()) - static_cast<unsigned char>(q.getR()));
    outDifference[1] = std::abs(static_cast<unsigned char>(p.getG()) - static_cast<unsigned char>(q.getG()));
    outDifference[2] = std::abs(static_cast<unsigned char>(p.getB()) - static_cast<unsigned char>(q.getB()));
}

ImageDifference::ImageDifference(
    const RGBImageUncompressed &expected, const RGBImageUncompressed &actual)
    : maximum(0), meanAbsolute(0.0), rootMeanSquare(0.0), fractionOver1(0.0), fractionOver8(0.0)
{
    const int width = expected.getXSize();
    const int height = expected.getYSize();
    long long sum = 0;
    long long squares = 0;
    long int over1 = 0;
    long int over8 = 0;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int difference[3];
            subtractPixels(expected, actual, x, y, difference);
            int largest = 0;
            for (int i = 0; i < 3; i++) {
                sum += difference[i];
                squares += difference[i] * difference[i];
                largest = difference[i] > largest ? difference[i] : largest;
            }
            maximum = largest > maximum ? largest : maximum;
            over1 += largest > 1;
            over8 += largest > 8;
        }
    }
    const double pixels = static_cast<double>(width) * height;
    if (pixels > 0.0) {
        meanAbsolute = static_cast<double>(sum) / (3.0 * pixels);
        rootMeanSquare = std::sqrt(static_cast<double>(squares) / (3.0 * pixels));
        fractionOver1 = static_cast<double>(over1) / pixels;
        fractionOver8 = static_cast<double>(over8) / pixels;
    }
}

int
ImageDifference::getMaximum() const
{
    return maximum;
}

double
ImageDifference::getMeanAbsolute() const
{
    return meanAbsolute;
}

double
ImageDifference::getRootMeanSquare() const
{
    return rootMeanSquare;
}

double
ImageDifference::getPeakSignalToNoiseRatio() const
{
    return rootMeanSquare > 0.0 ? 20.0 * std::log10(255.0 / rootMeanSquare) :
                                  java::Double::POSITIVE_INFINITY;
}

double
ImageDifference::getFractionOver1() const
{
    return fractionOver1;
}

double
ImageDifference::getFractionOver8() const
{
    return fractionOver8;
}

void
ImageDifference::createImage(const RGBImageUncompressed &expected,
    const RGBImageUncompressed &actual, RGBImageUncompressed &outDifference)
{
    outDifference.init(expected.getXSize(), expected.getYSize());
    for (int y = 0; y < expected.getYSize(); y++) {
        for (int x = 0; x < expected.getXSize(); x++) {
            int difference[3];
            subtractPixels(expected, actual, x, y, difference);
            char channels[3];
            for (int i = 0; i < 3; i++) {
                const int value = difference[i] * AMPLIFICATION;
                channels[i] = static_cast<char>(value > 255 ? 255 : value);
            }
            RGBPixel pixel(channels[0], channels[1], channels[2]);
            outDifference.putPixelRgb(x, y, &pixel);
        }
    }
}
