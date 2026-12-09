package vsdk.toolkit.io.geometry.obj;

import java.io.IOException;
import java.util.ArrayList;
import java.util.List;
import java.util.StringTokenizer;

/** The tokens of the lines of OBJ and MTL files. */
final class _ReaderObjLines
{
    private _ReaderObjLines()
    {
    }

    static List<String> tokens(String line)
    {
        List<String> tokens = new ArrayList<String>();
        StringTokenizer tokenizer = new StringTokenizer(line);
        while ( tokenizer.hasMoreTokens() ) {
            tokens.add(tokenizer.nextToken());
        }
        return tokens;
    }

    /** The token at the place of the line. */
    static String token(List<String> tokens, int at, String line)
        throws IOException
    {
        if ( at >= tokens.size() ) {
            throw malformed(line);
        }
        return tokens.get(at);
    }

    static IOException malformed(String line)
    {
        return new IOException("OBJ line \"" + line + "\" is malformed");
    }
}
