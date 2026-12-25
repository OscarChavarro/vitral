package vsdk.toolkit.io.geometry;

import java.io.IOException;
import java.util.ArrayList;

/**
A line of an ASE file: a node name such as `*MESH_VERTEX`, its values, and
whether it opens a block (it ends with `{`) or closes one (it is `}`).
Values in double quotes keep their spaces and lose the quotes.
*/
final class _ReaderAseLine
{
    private final int number;
    private final String key;
    private final ArrayList<String> values;
    private final boolean opensBlock;

    private _ReaderAseLine(int number, String key, ArrayList<String> values,
        boolean opensBlock)
    {
        this.number = number;
        this.key = key;
        this.values = values;
        this.opensBlock = opensBlock;
    }

    static _ReaderAseLine parse(String text, int number)
    {
        ArrayList<String> tokens = tokens(text);
        boolean opensBlock = !tokens.isEmpty() &&
            tokens.get(tokens.size() - 1).equals("{");

        if ( opensBlock ) {
            tokens.remove(tokens.size() - 1);
        }
        String key = tokens.isEmpty() ? "" : tokens.remove(0);
        return new _ReaderAseLine(number, key, tokens, opensBlock);
    }

    private static ArrayList<String> tokens(String text)
    {
        ArrayList<String> tokens = new ArrayList<String>();
        int i = 0;

        while ( i < text.length() ) {
            char c = text.charAt(i);
            int end;
            if ( Character.isWhitespace(c) ) {
                i++;
                continue;
            }
            if ( c == '"' ) {
                end = text.indexOf('"', i + 1);
                end = end < 0 ? text.length() : end;
                tokens.add(text.substring(i + 1, end));
                i = end + 1;
                continue;
            }
            if ( c == '{' || c == '}' ) {
                tokens.add(String.valueOf(c));
                i++;
                continue;
            }
            end = i;
            while ( end < text.length() &&
                    !Character.isWhitespace(text.charAt(end)) &&
                    "\"{}".indexOf(text.charAt(end)) < 0 ) {
                end++;
            }
            tokens.add(text.substring(i, end));
            i = end;
        }
        return tokens;
    }

    boolean closesBlock()
    {
        return key.equals("}");
    }

    String value(int index) throws IOException
    {
        if ( index >= values.size() ) {
            throw error("misses value " + (index + 1));
        }
        return values.get(index);
    }

    int intValue(int index) throws IOException
    {
        try {
            return Integer.parseInt(value(index));
        }
        catch ( NumberFormatException e ) {
            throw error("has \"" + values.get(index) +
                "\" where an integer is expected");
        }
    }

    double doubleValue(int index) throws IOException
    {
        try {
            return Double.parseDouble(value(index));
        }
        catch ( NumberFormatException e ) {
            throw error("has \"" + values.get(index) +
                "\" where a number is expected");
        }
    }

    /** Index of the value after the given one, or -1 when it is missing. */
    int indexAfter(String label)
    {
        int index = values.indexOf(label);

        return index < 0 || index + 1 >= values.size() ? -1 : index + 1;
    }

    IOException error(String problem)
    {
        return new IOException("ASE line " + number + " (" + key + ") " +
            problem);
    }

    public String getKey()
    {
        return key;
    }

    public boolean isOpensBlock()
    {
        return opensBlock;
    }
}
