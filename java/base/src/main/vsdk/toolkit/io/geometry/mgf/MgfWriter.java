package vsdk.toolkit.io.geometry.mgf;

import java.io.IOException;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.HashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.Cie;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
Writer of scenes of diffuse faces as an MGF file ([WARD1996]), in the order of its
calls: each material before the faces that use it, and the faces in the
object that is open. MgfReader gives back the same faces, materials and
objects.

<p>The materials have one side (`sides 1`), so the corners of a face go
counterclockwise seen from where it is lighted. Their colors are RGB of a
color space, which the reader has to use too (both have the default one of
Cie): they are written as a chromaticity and a photometric value. The vertices are
shared by all the faces of the file, and have no normal. Nothing is included
from other files.</p>
*/
public class MgfWriter {
    private static final int POINT_DIGITS = 6;
    private static final int COLOR_DIGITS = 9;
    // A channel with less than this part of the largest one is raised to it:
    // the digits of a saturated color can leave it out of the gamut
    private static final double SMALLEST_CHANNEL = 1.0e-6;
    // The reader skips the faces with more
    private static final int LARGEST_FACE = 100;

    /// BORROW: the output of the constructor; the caller closes it.
    private final PersistenceElement targetRef;
    /// BORROW: the color space of the constructor.
    private final Cie colorSpaceRef;
    private final Set<String> materials;
    private final Map<String, Integer> vertices;
    private String selectedMaterial;
    private int numberOfOpenObjects;

    /// BORROW: `inTargetRef`: it must outlive this writer.
    public MgfWriter(PersistenceElement inTargetRef)
    {
        this(inTargetRef, new Cie());
    }

    /// BORROW: `inTargetRef`, `inColorSpaceRef`: they must outlive this writer.
    public MgfWriter(PersistenceElement inTargetRef, Cie inColorSpaceRef)
    {
        targetRef = inTargetRef;
        colorSpaceRef = inColorSpaceRef;
        materials = new HashSet<String>();
        vertices = new HashMap<String, Integer>();
        selectedMaterial = null;
        numberOfOpenObjects = 0;
    }

    /** Each line of the text is a comment */
    public void writeComment(String text) throws IOException
    {
        for ( String line : text.split("\\R") ) {
            // A \ at the end of a line joins it with the next one
            targetRef.writeAsciiLine("# " + line.replace('\\', '/'));
        }
    }

    /**
    Writes a diffuse material.
    @param name an MGF name: letters, digits and punctuation, from a letter
    @param reflectance from 0 to less than 1 in each channel
    @param emittance W / m^2 in each channel; black for what is not a light
    */
    public void defineMaterial(String name, ColorRgb reflectance, ColorRgb emittance) throws IOException
    {
        checkName(name);
        if ( materials.contains(name) ) {
            throw new IllegalArgumentException("The material " + name + " is already in the file");
        }
        checkColor(reflectance, 1.0, name);
        checkColor(emittance, Double.MAX_VALUE, name);

        targetRef.writeAsciiLine("m " + name + " =");
        targetRef.writeAsciiLine("\tsides 1");
        writeComponent("rd", reflectance, 1.0);
        if ( !emittance.isBlack() ) {
            writeComponent("ed", emittance, efficacyOf(chromaticityOf(insideGamut(emittance))));
        }
        materials.add(name);
        selectedMaterial = name;
    }

    /** What follows is part of this object, which can be inside another one */
    public void beginObject(String name) throws IOException
    {
        checkName(name);
        targetRef.writeAsciiLine("o " + name);
        numberOfOpenObjects++;
    }

    public void endObject() throws IOException
    {
        if ( numberOfOpenObjects == 0 ) {
            throw new IllegalStateException("There is no open object");
        }
        targetRef.writeAsciiLine("o");
        numberOfOpenObjects--;
    }

    /**
    Writes a flat convex face.
    @param material name of a material that is already written
    @param cornersRef counterclockwise seen from where the face is lighted
    */
    /// BORROW: `cornersRef`: valid during the call.
    public void writeFace(String material, List<Vector3Dd> cornersRef) throws IOException
    {
        if ( !materials.contains(material) ) {
            throw new IllegalArgumentException("The material " + material + " is not in the file");
        }
        if ( cornersRef.size() < 3 || cornersRef.size() > LARGEST_FACE ) {
            throw new IllegalArgumentException("A face has from 3 to " + LARGEST_FACE + " corners");
        }
        List<String> places = new ArrayList<String>();
        for ( int i = 0; i < cornersRef.size(); i++ ) {
            places.add(placeOf(cornersRef.get(i)));
        }

        if ( !material.equals(selectedMaterial) ) {
            targetRef.writeAsciiLine("m " + material);
            selectedMaterial = material;
        }
        StringBuilder face = new StringBuilder("f");
        for ( int i = 0; i < places.size(); i++ ) {
            face.append(" v").append(vertexAt(places.get(i)));
        }
        targetRef.writeAsciiLine(face.toString());
    }

    /** Writes a vertex the first time that its place is used */
    private int vertexAt(String place) throws IOException
    {
        Integer known = vertices.get(place);
        if ( known != null ) {
            return known;
        }
        int number = vertices.size() + 1;
        vertices.put(place, number);
        targetRef.writeAsciiLine("v v" + number + " =");
        targetRef.writeAsciiLine("\tp " + place);
        return number;
    }

    private static String placeOf(Vector3Dd point)
    {
        return coordinate(point.x()) + " " + coordinate(point.y()) + " " + coordinate(point.z());
    }

    private static String coordinate(double value)
    {
        if ( !Double.isFinite(value) ) {
            throw new IllegalArgumentException("A corner has the coordinate " + value);
        }
        String text = VSDK.formatDouble(value, POINT_DIGITS);
        // Two writings of zero would be two vertices
        return text.equals("-0.000000") ? "0.000000" : text;
    }

    private void writeComponent(String entity, ColorRgb color, double scale) throws IOException
    {
        ColorRgb written = insideGamut(color);
        double[] chromaticity = chromaticityOf(written);
        double gray = colorSpaceRef.spectrumGray(written.getR(), written.getG(), written.getB());
        targetRef.writeAsciiLine("\tc");
        targetRef.writeAsciiLine("\t\tcxy " + VSDK.formatDouble(chromaticity[0], COLOR_DIGITS) + " " +
            VSDK.formatDouble(chromaticity[1], COLOR_DIGITS));
        targetRef.writeAsciiLine("\t" + entity + " " + VSDK.formatDouble(gray * scale, COLOR_DIGITS));
    }

    private static ColorRgb insideGamut(ColorRgb color)
    {
        double smallest = Math.max(color.getR(), Math.max(color.getG(), color.getB())) * SMALLEST_CHANNEL;
        return new ColorRgb(Math.max(color.getR(), smallest), Math.max(color.getG(), smallest),
            Math.max(color.getB(), smallest));
    }

    /** CIE (x, y) of a color; the one of white for black */
    /// OWN (return): new array; the caller holds it.
    private double[] chromaticityOf(ColorRgb color)
    {
        double[] rgb = {color.getR(), color.getG(), color.getB()};
        double[] xyz = new double[3];
        colorSpaceRef.transformColorFromRGB2XYZ(rgb, xyz);
        double sum = xyz[0] + xyz[1] + xyz[2];
        if ( sum <= 0.0 ) {
            return new double[] {colorSpaceRef.getWhiteX(), colorSpaceRef.getWhiteY()};
        }
        return new double[] {xyz[0] / sum, xyz[1] / sum};
    }

    /** Lumens per watt, as the reader takes them from the chromaticity of an emittance */
    /// BORROW: `chromaticityRef`: valid during the call.
    private static double efficacyOf(double[] chromaticityRef)
    {
        MgfColor color = new MgfColor();
        color.setChromaticity(chromaticityRef[0], chromaticityRef[1]);
        return color.withRepresentation(MgfColor.EFFICACY_IS_SET).getEfficacyInLumensPerWatt();
    }

    private static void checkColor(ColorRgb color, double limit, String name)
    {
        double[] channels = {color.getR(), color.getG(), color.getB()};
        for ( int i = 0; i < channels.length; i++ ) {
            // Written so that what is not a number is refused
            if ( !(channels[i] >= 0.0 && channels[i] < limit) ) {
                throw new IllegalArgumentException("The material " + name + " has the color " + color);
            }
        }
    }

    private static void checkName(String name)
    {
        if ( name == null || !_MgfTokenValidator.isName(name) ) {
            throw new IllegalArgumentException("\"" + name + "\" is not a name of MGF");
        }
    }
}
