package vsdk.toolkit.io.geometry.ply;

import java.io.IOException;
import java.io.InputStream;
import java.util.ArrayList;
import java.util.List;
import java.util.StringTokenizer;

/**
The header of a PLY file: its format and its elements, each with a number of
records and the properties of a record. Keywords are read in any case.
*/
final class _ReaderPlyHeader
{
    static final int ASCII = 0;
    static final int BINARY_LITTLE_ENDIAN = 1;
    static final int BINARY_BIG_ENDIAN = 2;

    /**
    A property of an element: a scalar of a type, or a list of values of a
    type preceded by their count, of the count type.
    */
    static final class Property
    {
        private final String name;
        private final boolean list;
        private final String countType;
        private final String type;

        Property(String name, String countType, String type)
        {
            this.name = name;
            this.list = countType != null;
            this.countType = countType;
            this.type = type;
        }

        /** True for the list of vertex indices of a face. */
        boolean isFaceIndexList()
        {
            return list &&
                (name.equals("vertex_indices") || name.equals("vertex_index"));
        }

        public String getName()
        {
            return name;
        }

        public boolean isList()
        {
            return list;
        }

        public String getCountType()
        {
            return countType;
        }

        public String getType()
        {
            return type;
        }
    }

    static final class Element
    {
        private final String name;
        private final int count;
        private final List<Property> properties = new ArrayList<Property>();

        Element(String name, int count)
        {
            this.name = name;
            this.count = count;
        }

        public String getName()
        {
            return name;
        }

        public int getCount()
        {
            return count;
        }

        public List<Property> getProperties()
        {
            return properties;
        }
    }

    private final int format;
    private final List<Element> elements;

    private _ReaderPlyHeader(int format, List<Element> elements)
    {
        this.format = format;
        this.elements = elements;
    }

    /**
    Reads the header up to its `end_header` line.
    @throws IllegalArgumentException when the stream is not PLY or its format
    is not supported
    @throws IOException when the header ends early or has a malformed line
    */
    static _ReaderPlyHeader read(InputStream in) throws IOException
    {
        String line = readLine(in);
        if ( line == null || !line.trim().equals("ply") ) {
            throw new IllegalArgumentException("input is not a PLY stream");
        }

        int format = ASCII;
        List<Element> elements = new ArrayList<Element>();
        for ( line = readLine(in); line != null; line = readLine(in) ) {
            List<String> tokens = splitWhitespace(line);
            if ( tokens.isEmpty() ) {
                continue;
            }
            String keyword = tokens.get(0).toLowerCase();
            if ( keyword.equals("end_header") ) {
                return new _ReaderPlyHeader(format, elements);
            }
            else if ( keyword.equals("format") ) {
                requireTokens(tokens, 2, line);
                format = format(tokens.get(1).toLowerCase());
            }
            else if ( keyword.equals("element") ) {
                requireTokens(tokens, 3, line);
                elements.add(new Element(tokens.get(1),
                    Integer.parseInt(tokens.get(2))));
            }
            else if ( keyword.equals("property") && !elements.isEmpty() ) {
                elements.get(elements.size() - 1).getProperties().add(
                    property(tokens, line));
            }
            // comment, obj_info and properties before any element are ignored
        }
        throw new IOException("PLY header ends before end_header");
    }

    private static int format(String name)
    {
        if ( name.equals("ascii") ) {
            return ASCII;
        }
        if ( name.equals("binary_little_endian") ) {
            return BINARY_LITTLE_ENDIAN;
        }
        if ( name.equals("binary_big_endian") ) {
            return BINARY_BIG_ENDIAN;
        }
        throw new IllegalArgumentException("unsupported PLY format: " + name);
    }

    /** `property type name` or `property list countType type name`. */
    private static Property property(List<String> tokens, String line)
        throws IOException
    {
        if ( tokens.size() >= 2 && tokens.get(1).equals("list") ) {
            requireTokens(tokens, 5, line);
            return new Property(tokens.get(4), tokens.get(2), tokens.get(3));
        }
        requireTokens(tokens, 3, line);
        return new Property(tokens.get(2), null, tokens.get(1));
    }

    private static void requireTokens(List<String> tokens, int count,
        String line) throws IOException
    {
        if ( tokens.size() < count ) {
            throw new IOException("PLY header line \"" + line +
                "\" is malformed");
        }
    }

    /**
    The next line, without its end (`\n`, and `\r` anywhere), or null at the
    end of the stream. The bytes are read one by one, since binary data may
    follow.
    */
    static String readLine(InputStream in) throws IOException
    {
        StringBuilder out = new StringBuilder();
        int value = in.read();
        if ( value < 0 ) {
            return null;
        }
        for ( ; value >= 0 && value != '\n'; value = in.read() ) {
            if ( value != '\r' ) {
                out.append((char)value);
            }
        }
        return out.toString();
    }

    static List<String> splitWhitespace(String line)
    {
        List<String> tokens = new ArrayList<String>();
        StringTokenizer tokenizer = new StringTokenizer(line);
        while ( tokenizer.hasMoreTokens() ) {
            tokens.add(tokenizer.nextToken());
        }
        return tokens;
    }

    public int getFormat()
    {
        return format;
    }

    public List<Element> getElements()
    {
        return elements;
    }
}
