#ifndef __VSDK_VGA_FONT_PERSISTENCE__
#define __VSDK_VGA_FONT_PERSISTENCE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

class PersistenceElement;
class VgaFont;

/**
Reads the fonts of the text mode of the VGA in the raw format of its BIOS
(the files .F08, .F14, .F16 ...): the rows of the 256 glyphs, glyph
after glyph, one byte for each row, so that the height of the glyphs is the
length of the font over 256.
*/
class VgaFontPersistence
{
  public:
    enum { MAXIMUM_GLYPH_HEIGHT = 32 };

  private:
    /// BORROW: string constant; never deleted.
    static const char *const FONT_TYPE;

    VgaFontPersistence();

  public:
    /**
    The font of the next length bytes, owned by the caller. Throws
    java::IOException when length is not that of a font of 1 to
    MAXIMUM_GLYPH_HEIGHT rows, or the font can not be read.
    C++ port note: NULL, with the message of the IOException of the cpp port
    in `outProblemRef`, when it fails (Turbo C++ 3.0 has no exceptions)
    */
    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static VgaFont *importFont(PersistenceElement &in, long length, String *outProblemRef);
};

#endif
