#include "java/io/IOException.h"
#include "java/lang/Double.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.h"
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
MgfWriter::writeLine(const String &line)
{
    if ( targetRef->writeAsciiLine(line.c_str()) != PERSISTENCE_OK ) {
        throw IOException("The MGF file cannot be written");
    }
}

void
MgfWriter::writeComment(const String &text)
{
    ArrayList<String> lines;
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
        lines.removeAt(lines.size() - 1);
    }
    for ( long k = 0; k < lines.size(); k++ ) {
        // A \ at the end of a line joins it with the next one
        writeLine(String("# ") + lines.get(k).replace("\\", "/"));
    }
}

void
MgfWriter::defineMaterial(const String &name, const ColorRgb &reflectance, const ColorRgb &emittance)
{
    checkName(name);
    if ( materials.contains(name) ) {
        throw IllegalArgumentException(String("The material ") + name + " is already in the file");
    }
    checkColor(reflectance, 1.0, name);
    checkColor(emittance, Double::MAX_VALUE, name);

    writeLine(String("m ") + name + " =");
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
MgfWriter::beginObject(const String &name)
{
    checkName(name);
    writeLine(String("o ") + name);
    numberOfOpenObjects++;
}

void
MgfWriter::endObject()
{
    if ( numberOfOpenObjects == 0 ) {
        throw IllegalStateException("There is no open object");
    }
    writeLine("o");
    numberOfOpenObjects--;
}

void
MgfWriter::writeFace(const String &material, const ArrayList<Vector3Dd> &corners)
{
    if ( !materials.contains(material) ) {
        throw IllegalArgumentException(String("The material ") + material + " is not in the file");
    }
    if ( corners.size() < 3 || corners.size() > LARGEST_FACE ) {
        throw IllegalArgumentException(String("A face has from 3 to ") + String::valueOf(LARGEST_FACE) + " corners");
    }
    ArrayList<String> places;
    for ( long i = 0; i < corners.size(); i++ ) {
        places.add(placeOf(corners.get(i)));
    }

    if ( !material.equals(selectedMaterial) ) {
        writeLine(String("m ") + material);
        selectedMaterial = material;
    }
    String face = "f";
    for ( long k = 0; k < places.size(); k++ ) {
        const int vertex = vertexAt(places.get(k));
        face += String(" v") + String::valueOf(vertex);
    }
    writeLine(face);
}

/**
Writes a vertex the first time that its place is used
*/
int
MgfWriter::vertexAt(const String &place)
{
    /// BORROW: value of `vertices`; valid in this function; never deleted here.
    const int *knownRef = vertices.get(place);
    if ( knownRef != NULL ) {
        return *knownRef;
    }
    const int number = (int)vertices.size() + 1;
    vertices.put(place, number);
    writeLine(String("v v") + String::valueOf(number) + " =");
    writeLine(String("\tp ") + place);
    return number;
}

String
MgfWriter::placeOf(const Vector3Dd &point)
{
    return coordinate(point.x()) + " " + coordinate(point.y()) + " " + coordinate(point.z());
}

String
MgfWriter::coordinate(double value)
{
    if ( !Double::isFinite(value) ) {
        throw IllegalArgumentException(String("A corner has the coordinate ") +
            Double::toString(value));
    }
    const String text = VSDK::formatDouble(value, POINT_DIGITS);
    // Two writings of zero would be two vertices
    if ( text.equals("-0.000000") ) {
        return "0.000000";
    }
    return text;
}

void
MgfWriter::writeComponent(const String &entity, const ColorRgb &color, double scale)
{
    const ColorRgb written = insideGamut(color);
    double x;
    double y;
    findChromaticity(written, &x, &y);
    const double gray = colorSpace.spectrumGray(written.getR(), written.getG(), written.getB());
    writeLine("\tc");
    writeLine(String("\t\tcxy ") + VSDK::formatDouble(x, COLOR_DIGITS) + " " +
        VSDK::formatDouble(y, COLOR_DIGITS));
    writeLine(String("\t") + entity + " " + VSDK::formatDouble(gray*scale, COLOR_DIGITS));
}

ColorRgb
MgfWriter::insideGamut(const ColorRgb &color)
{
    const double smallest = Math::max(color.getR(), Math::max(color.getG(), color.getB()))*
        SMALLEST_CHANNEL;
    return ColorRgb(Math::max(color.getR(), smallest), Math::max(color.getG(), smallest),
        Math::max(color.getB(), smallest));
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
MgfWriter::checkColor(const ColorRgb &color, double limit, const String &name)
{
    double channels[3];
    channels[0] = color.getR();
    channels[1] = color.getG();
    channels[2] = color.getB();
    for ( int i = 0; i < 3; i++ ) {
        // Written so that what is not a number is refused
        if ( !(channels[i] >= 0.0 && channels[i] < limit) ) {
            throw IllegalArgumentException(String("The material ") + name + " has the color <" +
                VSDK::formatDouble(channels[0]) + ", " + VSDK::formatDouble(channels[1]) + ", " +
                VSDK::formatDouble(channels[2]) + ">");
        }
    }
}

void
MgfWriter::checkName(const String &name)
{
    if ( !_MgfTokenValidator::isName(name) ) {
        throw IllegalArgumentException(String("\"") + name + "\" is not a name of MGF");
    }
}
