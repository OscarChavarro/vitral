package vsdk.toolkit.io.geometry;
import vsdk.toolkit.environment.geometry.curve.ParametricCurve;
import vsdk.toolkit.io.FilePersistenceElement;

/**
This is an abstract class to serve as a base in an abstract factory design
pattern that serves to load font file data from TrueType, Type1 and
other common font encoding schema.

The basic functionality that this must provide, is to extract a glyph
from a specified character from a font file.
*/
public abstract class FontReader extends FilePersistenceElement
{
    /// OWN (return): new object; the caller holds it.
    public abstract ParametricCurve extractGlyph(
        String fontFile, String characterAndItsContext);
}
