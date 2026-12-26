#include "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.h"
#include "vsdk/toolkit/media/font/VectorFont.h"

constexpr int VectorFont::WIDTH;
constexpr int VectorFont::HEIGHT;
constexpr double VectorFont::ADVANCE;

static const char *const GLYPHS[] = {
    "",                                 // space
    "2622 2120",                        // !
    "1614 3634",                        // "
    "1511 3531 0444 0242",              // #
    "4516050413334241301001 2620",      // $
    "0046 0616150506 3141403031",       // %
    "40051626350100201142",             // &
    "2624",                             // '
    "36242230",                         // (
    "16242210",                         // )
    "0145 0541 2521",                   // *
    "2521 0343",                        // +
    "211100",                           // ,
    "0343",                             // -
    "2021",                             // .
    "0046",                             // /
    "103041453616050110",               // 0
    "152620 1030",                      // 1
    "05163645440040",                   // 2
    "0516364544334241301001 1333",      // 3
    "30360242",                         // 4
    "460604344341301001",               // 5
    "46260401103041433303",             // 6
    "064610",                           // 7
    "13040516364544331302011030414233", // 8
    "433303051636454220",               // 9
    "2423 2120",                        // :
    "2423 211100",                      // ;
    "450341",                           // <
    "0444 0242",                        // =
    "054301",                           // >
    "05163645442322 2120",              // ?
    "33232233354535160501103040",       // @
    "0004264440 0242",                  // A
    "00063645443303 3342413000",        // B
    "4536160501103041",                 // C
    "00062644422000",                   // D
    "46060040 0333",                    // E
    "460600 0333",                      // F
    "45361605011030414323",             // G
    "0600 4640 0343",                   // H
    "1636 2620 1030",                   // I
    "4641301001",                       // J
    "0600 4602 1340",                   // K
    "060040",                           // L
    "0006234640",                       // M
    "00064046",                         // N
    "103041453616050110",               // O
    "00063645443303",                   // P
    "103041453616050110 2240",          // Q
    "00063645443303 2340",              // R
    "4536160504133342413010 1001",      // S
    "0646 2620",                        // T
    "060110304146",                     // U
    "062046",                           // V
    "0610233046",                       // W
    "0046 0640",                        // X
    "062346 2320",                      // Y
    "06460040",                         // Z
    "36262030",                         // [
    "0640",                             // backslash
    "16262010",                         // ]
    "042644",                           // ^
    "0040"                              // _
};

const char *
VectorFont::getPolylines(char character)
{
    char c = character;
    if ( c >= 'a' && c <= 'z' ) {
        c = static_cast<char>(c - 'a' + 'A');
    }
    switch ( c ) {
      case '`':
        return "1624";
      case '{':
        return "36251423122130";
      case '}':
        return "16253423322110";
      case '|':
        return "2620";
      case '~':
        return "03143243";
      default:
        break;
    }
    return c >= ' ' && c <= '_' ? GLYPHS[c - ' '] : "";
}

double
VectorFont::getTextWidth(const java::String &text, double height)
{
    return text.length() == 0 ? 0.0 :
        height * (ADVANCE * (text.length() - 1) + static_cast<double>(WIDTH) / HEIGHT);
}

void
VectorFont::addText(const java::String &text, double x, double y, double height, Calligraphic2DBuffer &outLines)
{
    const double unit = height / HEIGHT;
    for ( int i = 0; i < text.length(); i++ ) {
        const double left = x + i * height * ADVANCE;
        double lastX = 0.0;
        double lastY = 0.0;
        bool down = false;
        /// BORROW: constant text of the program.
        for ( const char *vertexRef = getPolylines(text.charAt(i)); *vertexRef != '\0'; ) {
            if ( *vertexRef == ' ' ) {
                down = false;
                vertexRef++;
                continue;
            }
            const double nextX = left + (vertexRef[0] - '0') * unit;
            const double nextY = y + (vertexRef[1] - '0') * unit;
            if ( down ) {
                outLines.add2DLine(lastX, lastY, nextX, nextY);
            }
            lastX = nextX;
            lastY = nextY;
            down = true;
            vertexRef += 2;
        }
    }
}
