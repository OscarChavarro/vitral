package vsdk.toolkit.io.image;

import java.io.InputStream;
import java.io.IOException;
import java.io.Reader;
import java.io.StreamTokenizer;

import vsdk.toolkit.media.palette.RGBColorPalette;
import vsdk.toolkit.io.FilePersistenceElement;

/**
This class contains the persistence operations to load and save
RGBColorPalettes. The colors of the palettes have components between 0 and 1,
which are stored as bytes from 0 to 255.
*/
public class RGBColorPalettePersistence extends FilePersistenceElement {

    /**
    This method reads a text formated stream in the style of GIMP
    palettes and from its data generates a RGBColorPalette. Each line that
    starts with three numbers, separated by blanks or commas, gives a color;
    the rest of the line (its name), the other lines and the comments, from
    `#` to the end of the line, are ignored.
    @return the RGBColorPalette builded from the source
    */
    /// OWN (return): new object; the caller holds it.
    public static RGBColorPalette importGimpPalette(Reader source)
    {
        /// OWN: returned to the caller.
        RGBColorPalette p = new RGBColorPalette();
        p.init(0);

        StreamTokenizer parser = new StreamTokenizer(source);

        parser.resetSyntax();
        parser.eolIsSignificant(true);
        parser.slashSlashComments(false);
        parser.slashStarComments(false);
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
        double[] rgb = new double[3];
        int index = 0;
        int tokenType;

        do {
            try {
                tokenType = parser.nextToken();
            }
            catch ( IOException e ) {
                break;
            }
            if ( tokenType == StreamTokenizer.TT_EOL ) {
                index = 0;
            }
            else if ( tokenType == StreamTokenizer.TT_NUMBER ) {
                if ( index < rgb.length ) {
                    rgb[index] = parser.nval / 255.0;
                }
                index++;
                if ( index == rgb.length ) {
                    p.addColor(rgb[0], rgb[1], rgb[2]);
                }
            }
        } while ( tokenType != StreamTokenizer.TT_EOF );

        return p;
    }

    /**
    This method reads a binary raw stream of consecutive RGB color values, a
    byte by component, up to its end, and closes it. An incomplete last color
    is ignored.
    @return the RGBColorPalette builded from the source
    */
    /// OWN (return): new object; the caller holds it.
    public static RGBColorPalette importRawPalette(InputStream source)
        throws IOException
    {
        /// OWN: returned to the caller.
        RGBColorPalette p = new RGBColorPalette();
        p.init(0);

        for ( ;; ) {
            int nr = source.read();
            int ng = source.read();
            int nb = source.read();
            if ( nr < 0 || ng < 0 || nb < 0 ) {
                break;
            }
            p.addColor(nr / 255.0, ng / 255.0, nb / 255.0);
        }

        source.close();
        return p;
    }
}
