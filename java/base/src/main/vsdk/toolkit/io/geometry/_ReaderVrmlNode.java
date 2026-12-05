package vsdk.toolkit.io.geometry;

import java.io.IOException;
import java.util.ArrayList;
import java.util.HashMap;

/**
A node of a VRML 97 file, such as `Transform { ... }`, with the values of its
fields as `_ReaderVrmlParser` read them. The value of a field is a list of
items: each item is a node, or the text of a number, a string (without its
quotes), TRUE or FALSE.
*/
final class _ReaderVrmlNode
{
    final String type;
    private final HashMap<String, ArrayList<Object>> fields =
        new HashMap<String, ArrayList<Object>>();

    _ReaderVrmlNode(String type)
    {
        this.type = type;
    }

    void setField(String name, ArrayList<Object> value)
    {
        fields.put(name, value);
    }

    boolean hasField(String name)
    {
        return fields.containsKey(name);
    }

    /** The nodes of the field, in order; empty when it has none. */
    ArrayList<_ReaderVrmlNode> nodes(String name)
    {
        ArrayList<_ReaderVrmlNode> nodes = new ArrayList<_ReaderVrmlNode>();

        for ( Object item : fields.getOrDefault(name,
                  new ArrayList<Object>()) ) {
            if ( item instanceof _ReaderVrmlNode ) {
                nodes.add((_ReaderVrmlNode)item);
            }
        }
        return nodes;
    }

    /** The first node of the field, or null. */
    _ReaderVrmlNode node(String name)
    {
        ArrayList<_ReaderVrmlNode> nodes = nodes(name);

        return nodes.isEmpty() ? null : nodes.get(0);
    }

    /**
    The numbers of the field, or the default values when the field is
    missing.
    @throws IOException when an item is not a number
    */
    double[] numbers(String name, double... defaults) throws IOException
    {
        ArrayList<Object> value = fields.get(name);

        if ( value == null ) {
            return defaults;
        }
        double[] numbers = new double[value.size()];
        int i;
        for ( i = 0; i < numbers.length; i++ ) {
            try {
                numbers[i] = Double.parseDouble(value.get(i).toString());
            }
            catch ( NumberFormatException e ) {
                throw new IOException("VRML field " + name + " of " + type +
                    " has \"" + value.get(i) + "\" where a number is expected");
            }
        }
        return numbers;
    }

    /** The boolean of the field, or the default value when it is missing. */
    boolean bool(String name, boolean defaultValue)
    {
        ArrayList<Object> value = fields.get(name);

        if ( value == null || value.isEmpty() ) {
            return defaultValue;
        }
        return value.get(0).equals("TRUE");
    }
}
