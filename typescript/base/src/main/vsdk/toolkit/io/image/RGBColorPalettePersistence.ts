import type { InputStream } from "../../../../java/io/InputStream.js";
import { IOException } from "../../../../java/io/IOException.js";
import type { Reader } from "../../../../java/io/Reader.js";
import { StreamTokenizer } from "../../../../java/io/StreamTokenizer.js";
import { RGBColorPalette } from "../../media/palette/RGBColorPalette.js";
import { FilePersistenceElement } from "../FilePersistenceElement.js";

/**
This class contains the persistence operations to load and save
RGBColorPalettes. The colors of the palettes have components between 0 and 1,
which are stored as bytes from 0 to 255.
*/
export class RGBColorPalettePersistence extends FilePersistenceElement {
    /**
    This method reads a text formated stream in the style of GIMP
    palettes and from its data generates a RGBColorPalette. Each line that
    starts with three numbers, separated by blanks or commas, gives a color;
    the rest of the line (its name), the other lines and the comments, from
    `#` to the end of the line, are ignored.
    @return the RGBColorPalette builded from the source
    */
    /// OWN (return): new object; the caller owns it
    public static importGimpPalette(source: Reader): RGBColorPalette {
        /// OWN: returned to the caller
        const p = new RGBColorPalette();
        p.init(0);

        const parser = new StreamTokenizer(source);
        const code = (c: string): number => c.charCodeAt(0);

        parser.resetSyntax();
        parser.eolIsSignificant(true);
        parser.slashSlashComments(false);
        parser.slashStarComments(false);
        parser.commentChar(code("#"));
        parser.whitespaceChars(code(" "), code(" "));
        parser.whitespaceChars(code(","), code(","));
        parser.whitespaceChars(code("\t"), code("\t"));
        parser.wordChars(code("A"), code("Z"));
        parser.wordChars(code("a"), code("z"));
        parser.wordChars(code("0"), code("9"));
        parser.wordChars(code("_"), code("_"));
        parser.parseNumbers();

        // The components read from the start of the line
        const rgb = [0.0, 0.0, 0.0];
        let index = 0;
        let tokenType: number;

        do {
            try {
                tokenType = parser.nextToken();
            } catch (e) {
                if (e instanceof IOException) {
                    break;
                }
                throw e;
            }
            if (tokenType === StreamTokenizer.TT_EOL) {
                index = 0;
            } else if (tokenType === StreamTokenizer.TT_NUMBER) {
                if (index < rgb.length) {
                    rgb[index] = parser.nval / 255.0;
                }
                index++;
                if (index === rgb.length) {
                    p.addColor(rgb[0]!, rgb[1]!, rgb[2]!);
                }
            }
        } while (tokenType !== StreamTokenizer.TT_EOF);

        return p;
    }

    /**
    This method reads a binary raw stream of consecutive RGB color values, a
    byte by component, up to its end, and closes it. An incomplete last color
    is ignored.
    @return the RGBColorPalette builded from the source
    */
    /// OWN (return): new object; the caller owns it
    public static importRawPalette(source: InputStream): RGBColorPalette {
        /// OWN: returned to the caller
        const p = new RGBColorPalette();
        p.init(0);

        for (;;) {
            const nr = source.read();
            const ng = source.read();
            const nb = source.read();
            if (nr < 0 || ng < 0 || nb < 0) {
                break;
            }
            p.addColor(nr / 255.0, ng / 255.0, nb / 255.0);
        }

        source.close();
        return p;
    }
}
