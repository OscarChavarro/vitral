#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/StreamTokenizer.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"
#include "vsdk/toolkit/io/image/RGBColorPalettePersistence.h"

RGBColorPalette*
RGBColorPalettePersistence::importGimpPalette(Reader& source)
{
    /// OWN: returned to the caller.
    RGBColorPalette* p = new RGBColorPalette();
    p->init(0);

    StreamTokenizer parser(source);

    parser.resetSyntax();
    parser.eolIsSignificant(TRUE);
    parser.slashSlashComments(FALSE);
    parser.slashStarComments(FALSE);
    parser.commentChar('#');
    parser.whitespaceChars(' ', ' ');
    parser.whitespaceChars(',', ',');
    parser.whitespaceChars('\t', '\t');
    parser.wordChars('A', 'Z');
    parser.wordChars('a', 'z');
    parser.wordChars('0', '9');
    parser.wordChars('_', '_');
    parser.parseNumbers();

    // The components read from the start of the line
    double rgb[3];
    int index = 0;
    int tokenType;

    do {
        tokenType = parser.nextToken();
        if ( tokenType == StreamTokenizer::TT_EOL ) {
            index = 0;
        }
        else if ( tokenType == StreamTokenizer::TT_NUMBER ) {
            if ( index < 3 ) {
                rgb[index] = parser.nval / 255.0;
            }
            index++;
            if ( index == 3 ) {
                p->addColor(rgb[0], rgb[1], rgb[2]);
            }
        }
    } while ( tokenType != StreamTokenizer::TT_EOF );

    return p;
}

RGBColorPalette*
RGBColorPalettePersistence::importRawPalette(InputStream& source)
{
    /// OWN: returned to the caller.
    RGBColorPalette* p = new RGBColorPalette();
    p->init(0);

    for ( ;; ) {
        int nr = source.read();
        int ng = source.read();
        int nb = source.read();
        if ( nr < 0 || ng < 0 || nb < 0 ) {
            break;
        }
        p->addColor(nr / 255.0, ng / 255.0, nb / 255.0);
    }

    source.close();
    return p;
}
