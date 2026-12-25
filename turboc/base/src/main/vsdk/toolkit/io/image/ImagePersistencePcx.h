#ifndef __VSDK_IMAGE_PERSISTENCE_PCX__
#define __VSDK_IMAGE_PERSISTENCE_PCX__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"

class PersistenceElement;
class RGBColorPalette;

/**
Writes an image of 256 indexed colors as a PCX file (version 5, one plane of 8 bits, run length encoded), as the
screenshots of the Doom engine: the header of HEADER_SIZE bytes, each index alone (an index with its two high bits
set goes after a run of 1, 0xC1), then PALETTE_MARKER and the 256 colors of the palette, 3 bytes each.
*/
class ImagePersistencePcx
{
  public:
    enum { HEADER_SIZE = 128 };
    enum { PALETTE_MARKER = 0x0C };
    enum { COLORS = 256 };

  private:
    static void addShort(ArrayList<unsigned char> &bytes, long value);
    static void addZeros(ArrayList<unsigned char> &bytes, long count);
    static long toByte(double component);

  public:
    /**
    Writes the image of width x height indexes, row by row, with the first COLORS colors of the palette. Throws
    java::IOException when a write fails.

    C++ port note: without exceptions (Turbo C++ 3.0), FALSE with the
    message of the IOException of the cpp port in `outProblemRef`. The bytes
    are written in pieces, as the count of PersistenceElement::writeBytes
    is an int (of 16 bits on Turbo C++ 3.0).
    */
    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN exportIndexedImage(PersistenceElement &out, const ArrayList<unsigned char> &indexes, long width,
                                      long height, const RGBColorPalette &palette, String *outProblemRef);
};

#endif
