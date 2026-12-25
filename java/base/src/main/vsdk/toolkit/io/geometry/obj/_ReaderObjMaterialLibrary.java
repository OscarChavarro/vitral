package vsdk.toolkit.io.geometry.obj;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileReader;
import java.io.IOException;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.material.SimpleMaterial;

/**
The materials of an OBJ material library (`.mtl`), in the order of the file.
The lines before the first `newmtl` define a material named `default`, which
is only in the library when there is such a line (comments aside). The
numbers are read as floats.
*/
final class _ReaderObjMaterialLibrary
{
    private final Map<String, SimpleMaterial> materials =
        new LinkedHashMap<String, SimpleMaterial>();

    /** An empty library. */
    _ReaderObjMaterialLibrary()
    {
    }

    /**
    Reads the library; a file that cannot be opened gives an empty library.
    @throws IOException when a line has fewer numbers than its keyword needs,
    or a number is malformed
    */
    static _ReaderObjMaterialLibrary read(File file) throws IOException
    {
        _ReaderObjMaterialLibrary library = new _ReaderObjMaterialLibrary();
        BufferedReader in;
        try {
            in = new BufferedReader(new FileReader(file));
        }
        catch ( IOException e ) {
            return library;
        }
        try ( in ) {
            SimpleMaterial material = newMaterial("default");
            // The default material is defined by its lines, a named one by
            // its newmtl line
            boolean defined = false;
            for ( String line = in.readLine(); line != null;
                  line = in.readLine() ) {
                List<String> tokens = _ReaderObjLines.tokens(line);
                if ( tokens.isEmpty() ) {
                    continue;
                }
                if ( tokens.get(0).equals("newmtl") ) {
                    if ( defined ) {
                        library.materials.put(material.getName(), material);
                    }
                    material = newMaterial(
                        _ReaderObjLines.token(tokens, 1, line));
                    defined = true;
                }
                else {
                    material = withProperty(material, tokens, line);
                    defined = defined || !tokens.get(0).startsWith("#");
                }
            }
            if ( defined ) {
                library.materials.put(material.getName(), material);
            }
        }
        return library;
    }

    private static SimpleMaterial newMaterial(String name)
    {
        return new SimpleMaterial().withDoubleSided(false).withName(name);
    }

    /** The material with the property of the line, when it is one. */
    private static SimpleMaterial withProperty(SimpleMaterial material,
        List<String> tokens, String line) throws IOException
    {
        switch ( tokens.get(0) ) {
            case "Ns":
                return material.withPhongExponent(number(tokens, 1, line));
            case "d":
                return material.withOpacity(number(tokens, 1, line));
            case "Tr":
                return material.withOpacity(1.0 - number(tokens, 1, line));
            case "Kd":
                return material.withDiffuse(color(tokens, line));
            case "Ka":
                return material.withAmbient(color(tokens, line));
            case "Ks":
                return material.withSpecular(color(tokens, line));
            case "Ke":
                return material.withEmission(color(tokens, line));
            case "Kt": case "Tf":
                return material.withTransmittance(color(tokens, line));
            case "Ni":
                return material.withIndexOfRefraction(
                    number(tokens, 1, line));
            default:
                // illum, texture maps and comments are not used
                return material;
        }
    }

    private static float number(List<String> tokens, int at, String line)
        throws IOException
    {
        String text = _ReaderObjLines.token(tokens, at, line);
        try {
            return Float.parseFloat(text);
        }
        catch ( NumberFormatException e ) {
            throw _ReaderObjLines.malformed(line);
        }
    }

    private static ColorRgb color(List<String> tokens, String line)
        throws IOException
    {
        return new ColorRgb(number(tokens, 1, line), number(tokens, 2, line),
            number(tokens, 3, line));
    }

    boolean isEmpty()
    {
        return materials.isEmpty();
    }

    /** The material with the name, or null. */
    /// BORROW (return): material of this library; valid while it lives and does not change; null if
    /// absent.
    SimpleMaterial get(String name)
    {
        return materials.get(name);
    }

    /** The first material of the file. */
    SimpleMaterial first()
    {
        return materials.values().iterator().next();
    }
}
