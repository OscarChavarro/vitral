#include <stdio.h>

#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_OUTLINE_H

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/curve/ParametricCurve.h"
#include "vsdk/toolkit/io/geometry/Freetype2FontReader.h"


/** `java.awt.geom.PathIterator` segment types. */
static const int SEG_MOVETO = 0;
static const int SEG_LINETO = 1;
static const int SEG_QUADTO = 2;
static const int SEG_CUBICTO = 3;
static const int SEG_CLOSE = 4;

/** One outline segment, as `PathIterator.currentSegment` reports it. */
class OutlineSegment {
private:
    int type;
    double coords[6];

public:
    explicit OutlineSegment(int inType = SEG_CLOSE) : type(inType)
    {
        for ( int i = 0; i < 6; i++ ) {
            coords[i] = 0.0;
        }
    }

    int getType() const { return type; }
    /// BORROW (return): array of 6 values of this segment; never deleted by the caller.
    const double* getCoords() const { return coords; }
    void setCoord(int index, double value) { coords[index] = value; }
};

class DecomposeState {
private:
    /// BORROW: list of segments of `extractGlyph`; valid during the outline decomposition.
    ArrayList<OutlineSegment>* segmentsRef;
    BOOLEAN open;

public:
    /// BORROW (return): the attribute `segmentsRef`; never deleted by the caller.
    ArrayList<OutlineSegment>* getSegmentsRef() const { return segmentsRef; }
    /// BORROW: `value`: kept in attribute `segmentsRef`; never deleted here.
    void setSegmentsRef(ArrayList<OutlineSegment>* value) { segmentsRef = value; }
    BOOLEAN isOpen() const { return open; }
    void setOpen(BOOLEAN value) { open = value; }
};

/** AWT's `F26Dot6ToFloat`, with its Y negation, into a path coordinate. */
/// BORROW: `vRef`: valid during the call; never deleted here.
static void setCoordinates(OutlineSegment& segment, int index, const FT_Vector* vRef)
{
    segment.setCoord(index, (double)((float)vRef->x / 64.0f));
    segment.setCoord(index + 1, (double)(-((float)vRef->y / 64.0f)));
}

/// BORROW: `stateRef`: valid during the call; never deleted here.
static void closeIfOpen(DecomposeState* stateRef)
{
    if ( stateRef->isOpen() ) {
        OutlineSegment close(SEG_CLOSE);
        stateRef->getSegmentsRef()->add(close);
        stateRef->setOpen(FALSE);
    }
}

/// BORROW: `toRef`, `userRef`: valid during the call; never deleted here.
static int moveTo(const FT_Vector* toRef, void* userRef)
{
    /// BORROW: parameter `userRef`; valid in this function; never deleted here.
    DecomposeState* stateRef = (DecomposeState*)userRef;
    closeIfOpen(stateRef);
    OutlineSegment segment(SEG_MOVETO);
    setCoordinates(segment, 0, toRef);
    stateRef->getSegmentsRef()->add(segment);
    stateRef->setOpen(TRUE);
    return 0;
}

/// BORROW: `toRef`, `userRef`: valid during the call; never deleted here.
static int lineTo(const FT_Vector* toRef, void* userRef)
{
    /// BORROW: parameter `userRef`; valid in this function; never deleted here.
    DecomposeState* stateRef = (DecomposeState*)userRef;
    OutlineSegment segment(SEG_LINETO);
    setCoordinates(segment, 0, toRef);
    stateRef->getSegmentsRef()->add(segment);
    return 0;
}

/// BORROW: `controlRef`, `toRef`, `userRef`: valid during the call; never deleted here.
static int conicTo(const FT_Vector* controlRef, const FT_Vector* toRef, void* userRef)
{
    /// BORROW: parameter `userRef`; valid in this function; never deleted here.
    DecomposeState* stateRef = (DecomposeState*)userRef;
    OutlineSegment segment(SEG_QUADTO);
    setCoordinates(segment, 0, controlRef);
    setCoordinates(segment, 2, toRef);
    stateRef->getSegmentsRef()->add(segment);
    return 0;
}

/// BORROW: `control1Ref`, `control2Ref`, `toRef`, `userRef`: valid during the call; never deleted
/// here.
static int cubicTo(const FT_Vector* control1Ref, const FT_Vector* control2Ref,
    const FT_Vector* toRef, void* userRef)
{
    /// BORROW: parameter `userRef`; valid in this function; never deleted here.
    DecomposeState* stateRef = (DecomposeState*)userRef;
    OutlineSegment segment(SEG_CUBICTO);
    setCoordinates(segment, 0, control1Ref);
    setCoordinates(segment, 2, control2Ref);
    setCoordinates(segment, 4, toRef);
    stateRef->getSegmentsRef()->add(segment);
    return 0;
}

/**
Decodes the first code point of an UTF-8 string, as Java takes the first
character of `characterAndItsContext` for the glyph vector.
*/
static unsigned long firstCodePoint(const String& text)
{
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const unsigned char* sRef = (const unsigned char*)text.c_str();
    if ( sRef == 0 || sRef[0] == 0 ) {
        return 0;
    }
    if ( sRef[0] < 0x80 ) {
        return sRef[0];
    }
    if ( (sRef[0] & 0xE0) == 0xC0 && sRef[1] != 0 ) {
        return ((unsigned long)(sRef[0] & 0x1F) << 6) | (sRef[1] & 0x3F);
    }
    if ( (sRef[0] & 0xF0) == 0xE0 && sRef[1] != 0 && sRef[2] != 0 ) {
        return ((unsigned long)(sRef[0] & 0x0F) << 12) |
            ((unsigned long)(sRef[1] & 0x3F) << 6) | (sRef[2] & 0x3F);
    }
    if ( (sRef[0] & 0xF8) == 0xF0 && sRef[1] != 0 && sRef[2] != 0 && sRef[3] != 0 ) {
        return ((unsigned long)(sRef[0] & 0x07) << 18) |
            ((unsigned long)(sRef[1] & 0x3F) << 12) |
            ((unsigned long)(sRef[2] & 0x3F) << 6) | (sRef[3] & 0x3F);
    }
    return sRef[0];
}

/// BORROW: `lastAddedEndpointRef`: valid during the call; never deleted here.
static BOOLEAN shouldAddEndpoint(const Vector3Dd* lastAddedEndpointRef,
    const Vector3Dd& candidateEndpoint)
{
    return lastAddedEndpointRef == 0 ||
        lastAddedEndpointRef->subtract(candidateEndpoint).length() >= VSDK::EPSILON;
}

/// BORROW: `curveRef`: valid during the call; never deleted here.
static void attachBezierControlToPreviousPoint(ParametricCurve* curveRef,
    const Vector3Dd& controlPoint)
{
    if ( curveRef->getPointSize() == 0 ) {
        return;
    }

    int lastIndex = curveRef->getPointSize() - 1;
    ArrayList<Vector3Dd> previous = curveRef->getPointVector(lastIndex);
    if ( previous.size() == 0 ) {
        return;
    }

    if ( previous.size() >= 3 ) {
        previous.set(2, controlPoint);
        curveRef->setPointAt(previous, lastIndex);
        return;
    }

    // C++ port note: Java leaves the missing tangent slot null; a zero
    // vector stands for it here
    ArrayList<Vector3Dd> expanded;
    expanded.add(previous.get(0));
    if ( previous.size() > 1 ) {
        expanded.add(previous.get(1));
    }
    else {
        expanded.add(Vector3Dd());
    }
    expanded.add(controlPoint);
    curveRef->setPointAt(expanded, lastIndex);
}


Freetype2FontReader::Freetype2FontReader()
    : library(0), currentFace(0)
{
    /// OWN: handed to attribute `library`; released with `FT_Done_FreeType` in the destructor.
    FT_Library ftLibrary;
    if ( FT_Init_FreeType(&ftLibrary) == 0 ) {
        library = ftLibrary;
    }
}

Freetype2FontReader::~Freetype2FontReader()
{
    releaseFace();
    if ( library != 0 ) {
        FT_Done_FreeType((FT_Library)library);
    }
}

void Freetype2FontReader::releaseFace()
{
    if ( currentFace != 0 ) {
        FT_Done_Face((FT_Face)currentFace);
        currentFace = 0;
    }
}

ParametricCurve* Freetype2FontReader::extractGlyph(const String& fontFile,
    const String& characterAndItsContext)
{
    //-----------------------------------------------------------------
    float factor = 10.0f;
    if ( currentFace == 0 || fileName.length() == 0 || !(fontFile.equals(fileName)) ) {
        fileName = fontFile;
        releaseFace();
        /// OWN: handed to attribute `currentFace`, or released here with `FT_Done_Face` if its size
        /// fails.
        FT_Face face;
        if ( library == 0 ||
             FT_New_Face((FT_Library)library, fontFile.c_str(), 0, &face) != 0 ) {
            fprintf(stderr, "Error loading font file %s\n", fontFile.c_str());
            return 0;
        }
        // AWT's `deriveFont(10)`: ten points at 72 dpi, ten pixels per em
        if ( FT_Set_Char_Size(face, 0, (FT_F26Dot6)(factor * 64), 72, 72) != 0 ) {
            FT_Done_Face(face);
            fprintf(stderr, "Error loading font file %s\n", fontFile.c_str());
            return 0;
        }
        currentFace = face;
    }

    /// BORROW: `currentFace`; valid in this function; never deleted here.
    FT_Face faceRef = (FT_Face)currentFace;

    //- Glyph analisys -------------------------------------------
    // AWT's `FontRenderContext(identity, antialiased, fractional metrics)`
    // loads the outline without hinting
    FT_UInt glyphIndex = FT_Get_Char_Index(faceRef, firstCodePoint(characterAndItsContext));
    if ( FT_Load_Glyph(faceRef, glyphIndex, FT_LOAD_NO_HINTING | FT_LOAD_NO_BITMAP) != 0 ||
         faceRef->glyph->format != FT_GLYPH_FORMAT_OUTLINE ) {
        fprintf(stderr, "Glyph outline is null for [%s] in font %s\n",
            characterAndItsContext.c_str(), fontFile.c_str());
        return 0;
    }

    ArrayList<OutlineSegment> p;
    DecomposeState state;
    state.setSegmentsRef(&p);
    state.setOpen(FALSE);
    FT_Outline_Funcs funcs;
    funcs.move_to = moveTo;
    funcs.line_to = lineTo;
    funcs.conic_to = conicTo;
    funcs.cubic_to = cubicTo;
    funcs.shift = 0;
    funcs.delta = 0;
    if ( FT_Outline_Decompose(&faceRef->glyph->outline, &funcs, &state) != 0 ) {
        fprintf(stderr, "Glyph outline is null for [%s] in font %s\n",
            characterAndItsContext.c_str(), fontFile.c_str());
        return 0;
    }
    closeIfOpen(&state);

    /// OWN: deleted in this function, returned to the caller.
    ParametricCurve* curve = new ParametricCurve();
    BOOLEAN endIt = FALSE;
    int code;
    BOOLEAN hasLastAddedEndpoint = FALSE;
    Vector3Dd lastAddedEndpoint;

    for ( long s = 0; s < p.size(); s++ ) {
        /// BORROW: array `coords`; valid in this function; never deleted here.
        const double* coordsRef = p.get(s).getCoords();
        int type = p.get(s).getType();
        ArrayList<Vector3Dd> pointParameters;

        code = 0;
        switch ( type ) {
          case SEG_CUBICTO:
            code = 4;
            break;
          case SEG_LINETO:
            code = 1;
            break;
          case SEG_MOVETO:
            code = 0;
            break;
          case SEG_QUADTO:
            code = 2;
            break;
          case SEG_CLOSE:
            code = 3;
            break;
          default:
            printf("AwtFontReader.extractGlyph: UNKNOWN");
            break;
        }

        if ( !endIt ) {
            switch ( code ) {
              case 0:
                curve->addPoint(ArrayList<Vector3Dd>(), ParametricCurve::BREAK);
                hasLastAddedEndpoint = FALSE;

                pointParameters.add(Vector3Dd(coordsRef[0]/factor, -coordsRef[1]/factor, 0));
                if ( shouldAddEndpoint(hasLastAddedEndpoint ? &lastAddedEndpoint : 0,
                         pointParameters.get(0)) ) {
                    curve->addPoint(pointParameters, ParametricCurve::CORNER);
                    lastAddedEndpoint = pointParameters.get(0);
                    hasLastAddedEndpoint = TRUE;
                }
                break;
              case 1:
                pointParameters.add(Vector3Dd(coordsRef[0]/factor, -coordsRef[1]/factor, 0));
                if ( shouldAddEndpoint(hasLastAddedEndpoint ? &lastAddedEndpoint : 0,
                         pointParameters.get(0)) ) {
                    curve->addPoint(pointParameters, ParametricCurve::CORNER);
                    lastAddedEndpoint = pointParameters.get(0);
                    hasLastAddedEndpoint = TRUE;
                }
                break;
              case 2:
                // Note the inverse order of awt with respect to VSDK!
                pointParameters.add(Vector3Dd(coordsRef[2]/factor, -coordsRef[3]/factor, 0));
                pointParameters.add(Vector3Dd(coordsRef[0]/factor, -coordsRef[1]/factor, 0));
                if ( shouldAddEndpoint(hasLastAddedEndpoint ? &lastAddedEndpoint : 0,
                         pointParameters.get(0)) ) {
                    curve->addPoint(pointParameters, ParametricCurve::QUAD);
                    lastAddedEndpoint = pointParameters.get(0);
                    hasLastAddedEndpoint = TRUE;
                }
                break;
              case 3:
                //endIt = true;
                break;
              case 4:
                pointParameters.add(Vector3Dd(coordsRef[4]/factor, -coordsRef[5]/factor, 0));
                pointParameters.add(Vector3Dd(coordsRef[2]/factor, -coordsRef[3]/factor, 0));
                if ( shouldAddEndpoint(hasLastAddedEndpoint ? &lastAddedEndpoint : 0,
                         pointParameters.get(0)) ) {
                    attachBezierControlToPreviousPoint(curve,
                        Vector3Dd(coordsRef[0]/factor, -coordsRef[1]/factor, 0));
                    curve->addPoint(pointParameters, ParametricCurve::BEZIER);
                    lastAddedEndpoint = pointParameters.get(0);
                    hasLastAddedEndpoint = TRUE;
                }
                break;
              default:
                break;
            }
        }
    }

    if ( curve->getPointSize() < 2 ) {
        fprintf(stderr, "Glyph [%s] in font %s produced too few curve segments\n",
            characterAndItsContext.c_str(), fontFile.c_str());
        delete curve;
        return 0;
    }

    return curve;
}
