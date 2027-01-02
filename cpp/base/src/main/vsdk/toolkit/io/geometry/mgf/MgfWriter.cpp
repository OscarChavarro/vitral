#include "java/io/IOException.h"
#include "java/lang/Double.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfColor.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfWriter.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfTokenValidator.h"

static const int POINT_DIGITS = 6;
static const int COLOR_DIGITS = 9;
// A channel with less than this part of the largest one is raised to it:
// the digits of a saturated color can leave it out of the gamut
static const double SMALLEST_CHANNEL = 1.0e-6;
// The reader skips the faces with more
static const int LARGEST_FACE = 100;

MgfWriter::MgfWriter(PersistenceElement *targetRef): targetRef(targetRef), numberOfOpenObjects(0)
{
}

MgfWriter::MgfWriter(PersistenceElement *targetRef, const Cie &colorSpace):
    targetRef(targetRef), colorSpace(colorSpace), numberOfOpenObjects(0)
{
}

void
MgfWriter::writeLine(const java::String &line)
{
    if ( targetRef->writeAsciiLine(line.c_str()) != PERSISTENCE_OK ) {
        throw java::IOException("The MGF file cannot be written");
    }
}

void
MgfWriter::writeComment(const java::String &text)
{
    java::ArrayList<java::String> lines;
    int start = 0;
    const int length = (int)text.length();
    for ( int i = 0; i < length; i++ ) {
        if ( text.charAt(i) == '\n' || text.charAt(i) == '\r' ) {
            lines.add(text.substring(start, i));
            if ( text.charAt(i) == '\r' && i + 1 < length && text.charAt(i + 1) == '\n' ) {
                i++;
            }
            start = i + 1;
        }
    }
    lines.add(text.substring(start));
    // The empty lines of the end are left out
    while ( length > 0 && !lines.isEmpty() && lines.get(lines.size() - 1).length() == 0 ) {
        lines.remove(lines.size() - 1);
    }
    for ( long k = 0; k < lines.size(); k++ ) {
        // A \ at the end of a line joins it with the next one
        writeLine(java::String("# ") + lines.get(k).replace("\\", "/"));
    }
}

void
MgfWriter::defineMaterial(const java::String &name, const ColorRgb &reflectance, const ColorRgb &emittance)
{
    checkName(name);
    if ( materials.contains(name) ) {
        throw java::IllegalArgumentException(java::String("The material ") + name + " is already in the file");
    }
    checkColor(reflectance, 1.0, name);
    checkColor(emittance, java::Double::MAX_VALUE, name);

    writeLine(java::String("m ") + name + " =");
    writeLine("\tsides 1");
    writeComponent("rd", reflectance, 1.0);
    if ( !emittance.isBlack() ) {
        double x;
        double y;
        findChromaticity(insideGamut(emittance), &x, &y);
        writeComponent("ed", emittance, efficacyOf(x, y));
    }
    materials.add(name);
    selectedMaterial = name;
}

void
MgfWriter::beginObject(const java::String &name)
{
    checkName(name);
    writeLine(java::String("o ") + name);
    numberOfOpenObjects++;
}

void
MgfWriter::endObject()
{
    if ( numberOfOpenObjects == 0 ) {
        throw java::IllegalStateException("There is no open object");
    }
    writeLine("o");
    numberOfOpenObjects--;
}

void
MgfWriter::writeFace(const java::String &material, const java::ArrayList<Vector3Dd> &corners)
{
    if ( !materials.contains(material) ) {
        throw java::IllegalArgumentException(java::String("The material ") + material + " is not in the file");
    }
    if ( corners.size() < 3 || corners.size() > LARGEST_FACE ) {
        throw java::IllegalArgumentException(java::String::format("A face has from 3 to %d corners", LARGEST_FACE));
    }
    java::ArrayList<java::String> places;
    for ( long i = 0; i < corners.size(); i++ ) {
        places.add(placeOf(corners.get(i)));
    }

    if ( !material.equals(selectedMaterial) ) {
        writeLine(java::String("m ") + material);
        selectedMaterial = material;
    }
    java::String face = "f";
    for ( long k = 0; k < places.size(); k++ ) {
        const int vertex = vertexAt(places.get(k));
        face += java::String::format(" v%d", vertex);
    }
    writeLine(face);
}

/**
Writes a vertex the first time that its place is used
*/
int
MgfWriter::vertexAt(const java::String &place)
{
    /// BORROW: value of `vertices`; valid in this function; never deleted here.
    const int *knownRef = vertices.get(place);
    if ( knownRef != nullptr ) {
        return *knownRef;
    }
    const int number = (int)vertices.size() + 1;
    vertices.put(place, number);
    writeLine(java::String::format("v v%d =", number));
    writeLine(java::String("\tp ") + place);
    return number;
}

java::String
MgfWriter::placeOf(const Vector3Dd &point)
{
    return coordinate(point.x()) + " " + coordinate(point.y()) + " " + coordinate(point.z());
}

java::String
MgfWriter::coordinate(double value)
{
    if ( !java::Double::isFinite(value) ) {
        throw java::IllegalArgumentException(java::String("A corner has the coordinate ") +
            java::Double::toString(value));
    }
    const java::String text = VSDK::formatDouble(value, POINT_DIGITS);
    // Two writings of zero would be two vertices
    return text.equals("-0.000000") ? java::String("0.000000") : text;
}

void
MgfWriter::writeComponent(const java::String &entity, const ColorRgb &color, double scale)
{
    const ColorRgb written = insideGamut(color);
    double x;
    double y;
    findChromaticity(written, &x, &y);
    const double gray = colorSpace.spectrumGray(written.getR(), written.getG(), written.getB());
    writeLine("\tc");
    writeLine(java::String("\t\tcxy ") + VSDK::formatDouble(x, COLOR_DIGITS) + " " +
        VSDK::formatDouble(y, COLOR_DIGITS));
    writeLine(java::String("\t") + entity + " " + VSDK::formatDouble(gray*scale, COLOR_DIGITS));
}

ColorRgb
MgfWriter::insideGamut(const ColorRgb &color)
{
    const double smallest = java::Math::max(color.getR(), java::Math::max(color.getG(), color.getB()))*
        SMALLEST_CHANNEL;
    return ColorRgb(java::Math::max(color.getR(), smallest), java::Math::max(color.getG(), smallest),
        java::Math::max(color.getB(), smallest));
}

/**
CIE (x, y) of a color; the one of white for black
*/
void
MgfWriter::findChromaticity(const ColorRgb &color, double *xRef, double *yRef) const
{
    double rgb[3];
    double xyz[3];
    rgb[0] = color.getR();
    rgb[1] = color.getG();
    rgb[2] = color.getB();
    colorSpace.transformColorFromRGB2XYZ(rgb, xyz);
    const double sum = xyz[0] + xyz[1] + xyz[2];
    if ( sum <= 0.0 ) {
        *xRef = colorSpace.getWhiteX();
        *yRef = colorSpace.getWhiteY();
        return;
    }
    *xRef = xyz[0]/sum;
    *yRef = xyz[1]/sum;
}

/**
Lumens per watt, as the reader takes them from the chromaticity of an emittance
*/
double
MgfWriter::efficacyOf(double x, double y)
{
    MgfColor color;
    color.setChromaticity(x, y);
    return color.withRepresentation(MgfColor::EFFICACY_IS_SET).getEfficacyInLumensPerWatt();
}

void
MgfWriter::checkColor(const ColorRgb &color, double limit, const java::String &name)
{
    double channels[3];
    channels[0] = color.getR();
    channels[1] = color.getG();
    channels[2] = color.getB();
    for ( int i = 0; i < 3; i++ ) {
        // Written so that what is not a number is refused
        if ( !(channels[i] >= 0.0 && channels[i] < limit) ) {
            throw java::IllegalArgumentException(java::String("The material ") + name + " has the color <" +
                VSDK::formatDouble(channels[0]) + ", " + VSDK::formatDouble(channels[1]) + ", " +
                VSDK::formatDouble(channels[2]) + ">");
        }
    }
}

void
MgfWriter::checkName(const java::String &name)
{
    if ( !_MgfTokenValidator::isName(name) ) {
        throw java::IllegalArgumentException(java::String("\"") + name + "\" is not a name of MGF");
    }
}
