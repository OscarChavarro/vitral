package vsdk.toolkit.io.xml;

import java.nio.charset.StandardCharsets;
import java.util.ArrayList;

import vsdk.toolkit.io.FilePersistenceElement;

/**
Basic processing of one line of XML code: it is split into the `XmlNode`
segments of its tags and of the texts between them, so that a filter can
write the line again from them.

A tag `<name a="v" b='w' c=x d>` gives a node with its name and a parameter
by attribute, whose value is the quoted or unquoted text after `=`, or null
when it has none. Inside quotes, `<`, `>`, `=` and blanks are part of the
value. A tag that ends with `/>` is closed, and a closing tag `</name>` is
named "/name". A tag that is not ended in the line runs up to its end.

The texts out of the tags, comments `<!-- ... -->` included, give `_NOTAG_`
nodes whose content is the text as it is in the line. The text is decoded as
UTF-8, and the source positions count bytes.
*/
public class XmlImporter extends FilePersistenceElement
{
    private static final String COMMENT_START = "<!--";
    private static final String COMMENT_END = "-->";

    public ArrayList<XmlNode> importFromLine(String line)
    {
        return importFromByteArray(line.getBytes(StandardCharsets.UTF_8));
    }

    public ArrayList<XmlNode> importFromByteArray(byte arr[])
    {
        ArrayList<XmlNode> list = new ArrayList<XmlNode>();
        int start = 0;
        while ( start < arr.length ) {
            int end;
            XmlNode node;
            if ( startsWith(arr, start, COMMENT_START) ) {
                end = commentEnd(arr, start);
                node = new XmlNode(XmlNode.NOTAG_NAME, text(arr, start, end));
            }
            else if ( arr[start] == '<' ) {
                end = tagEnd(arr, start);
                node = tagNode(arr, start, end);
            }
            else {
                end = start;
                while ( end + 1 < arr.length && arr[end + 1] != '<' ) {
                    end++;
                }
                node = new XmlNode(XmlNode.NOTAG_NAME, text(arr, start, end));
            }
            node.setSourceStart(start);
            node.setSourceEnd(end);
            list.add(node);
            start = end + 1;
        }
        return list;
    }

    /// The bytes from start to end, both included, as UTF-8 text
    private static String text(byte arr[], int start, int end)
    {
        return new String(arr, start, end - start + 1, StandardCharsets.UTF_8);
    }

    private static boolean startsWith(byte arr[], int start, String prefix)
    {
        if ( start + prefix.length() > arr.length ) {
            return false;
        }
        for ( int i = 0; i < prefix.length(); i++ ) {
            if ( arr[start + i] != prefix.charAt(i) ) {
                return false;
            }
        }
        return true;
    }

    private static boolean isBlank(byte b)
    {
        return b == ' ' || b == '\t' || b == '\r' || b == '\n';
    }

    private static boolean isQuote(byte b)
    {
        return b == '"' || b == '\'';
    }

    /**
    @return the position of the last byte of the comment, or of the line
    */
    private static int commentEnd(byte arr[], int start)
    {
        for ( int i = start + COMMENT_START.length(); i < arr.length; i++ ) {
            if ( startsWith(arr, i, COMMENT_END) ) {
                return i + COMMENT_END.length() - 1;
            }
        }
        return arr.length - 1;
    }

    /**
    @return the position of the `>` that ends the tag, out of quotes, or of
    the last byte of the line
    */
    private static int tagEnd(byte arr[], int start)
    {
        byte delimiter = 0;
        for ( int i = start + 1; i < arr.length; i++ ) {
            if ( delimiter != 0 ) {
                if ( arr[i] == delimiter ) {
                    delimiter = 0;
                }
            }
            else if ( isQuote(arr[i]) ) {
                delimiter = arr[i];
            }
            else if ( arr[i] == '>' ) {
                return i;
            }
        }
        return arr.length - 1;
    }

    /**
    @return the node of the tag from start (its `<`) to end
    */
    private static XmlNode tagNode(byte arr[], int start, int end)
    {
        // The name and the attributes are between the "<" and the ">" or "/>"
        int limit = (arr[end] == '>') ? end : end + 1;
        int last = limit - 1;
        while ( last > start && isBlank(arr[last]) ) {
            last--;
        }
        boolean closed = last > start + 1 && arr[last] == '/';
        if ( closed ) {
            limit = last;
        }

        XmlNode node = null;
        boolean onValue = false;
        int i = start + 1;
        while ( i < limit ) {
            if ( isBlank(arr[i]) ) {
                i++;
            }
            else if ( arr[i] == '=' ) {
                onValue = true;
                i++;
            }
            else if ( isQuote(arr[i]) ) {
                // Quoted texts are only values
                int close = i + 1;
                while ( close < limit && arr[close] != arr[i] ) {
                    close++;
                }
                if ( node != null && onValue ) {
                    node.addString(text(arr, i + 1, close - 1));
                }
                onValue = false;
                i = close + 1;
            }
            else {
                int wordEnd = i;
                while ( wordEnd < limit && !isBlank(arr[wordEnd]) &&
                        arr[wordEnd] != '=' && !isQuote(arr[wordEnd]) ) {
                    wordEnd++;
                }
                String word = text(arr, i, wordEnd - 1);
                if ( node == null ) {
                    node = new XmlNode(word);
                }
                else if ( onValue ) {
                    node.addString(word);
                }
                else {
                    node.addIdentifier(word);
                }
                onValue = false;
                i = wordEnd;
            }
        }

        if ( node == null ) {
            node = new XmlNode("");
        }
        node.setClosed(closed);
        return node;
    }
}
