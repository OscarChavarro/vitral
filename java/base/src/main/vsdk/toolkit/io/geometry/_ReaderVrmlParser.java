package vsdk.toolkit.io.geometry;

import java.io.IOException;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashMap;
import java.util.HashSet;

/**
Parser of the text of a VRML 97 file into its tree of `_ReaderVrmlNode`.

<p>It knows the syntax but not the node types, so it tells field values
apart by their look: a value is a list in brackets, a node (`DEF`, `USE`,
`NULL` or a name followed by `{`), or a run of numbers, strings, TRUE and
FALSE. `USE` gives the node that `DEF` named. Prototypes, routes and the
interface declarations of scripts are skipped. Commas are white space and
`#` starts a comment.</p>
*/
final class _ReaderVrmlParser
{
    private static final HashSet<String> BOOLEANS =
        new HashSet<String>(Arrays.asList("TRUE", "FALSE"));

    private static final class Token
    {
        final String text;
        final boolean quoted;
        final int line;

        Token(String text, boolean quoted, int line)
        {
            this.text = text;
            this.quoted = quoted;
            this.line = line;
        }
    }

    private final ArrayList<Token> tokens = new ArrayList<Token>();
    private final HashMap<String, _ReaderVrmlNode> definitions =
        new HashMap<String, _ReaderVrmlNode>();
    private int next = 0;

    private _ReaderVrmlParser(String text)
    {
        tokenize(text);
    }

    /** The nodes at the top level of the file. */
    static ArrayList<_ReaderVrmlNode> parse(String text) throws IOException
    {
        _ReaderVrmlParser parser = new _ReaderVrmlParser(text);
        ArrayList<_ReaderVrmlNode> nodes = new ArrayList<_ReaderVrmlNode>();

        while ( parser.next < parser.tokens.size() ) {
            if ( !parser.skipDeclaration() ) {
                parser.addNode(nodes);
            }
        }
        return nodes;
    }

    //= Tokens ==============================================================

    private void tokenize(String text)
    {
        int line = 1;
        int i = 0;

        while ( i < text.length() ) {
            char c = text.charAt(i);
            if ( c == '\n' ) {
                line++;
                i++;
            }
            else if ( Character.isWhitespace(c) || c == ',' ) {
                i++;
            }
            else if ( c == '#' ) {
                while ( i < text.length() && text.charAt(i) != '\n' ) {
                    i++;
                }
            }
            else if ( "{}[]".indexOf(c) >= 0 ) {
                tokens.add(new Token(String.valueOf(c), false, line));
                i++;
            }
            else if ( c == '"' ) {
                StringBuilder string = new StringBuilder();
                int start = line;
                for ( i++; i < text.length() && text.charAt(i) != '"'; i++ ) {
                    if ( text.charAt(i) == '\\' && i + 1 < text.length() ) {
                        i++;
                    }
                    if ( text.charAt(i) == '\n' ) {
                        line++;
                    }
                    string.append(text.charAt(i));
                }
                tokens.add(new Token(string.toString(), true, start));
                i++;
            }
            else {
                int end = i;
                while ( end < text.length() &&
                        !Character.isWhitespace(text.charAt(end)) &&
                        ",#\"{}[]".indexOf(text.charAt(end)) < 0 ) {
                    end++;
                }
                tokens.add(new Token(text.substring(i, end), false, line));
                i = end;
            }
        }
    }

    private Token peek(int ahead)
    {
        return next + ahead < tokens.size() ? tokens.get(next + ahead) : null;
    }

    private boolean nextIs(String text)
    {
        Token token = peek(0);

        return token != null && !token.quoted && token.text.equals(text);
    }

    private Token take() throws IOException
    {
        if ( next >= tokens.size() ) {
            throw new IOException("VRML file ends inside a node");
        }
        return tokens.get(next++);
    }

    private void expect(String text) throws IOException
    {
        Token token = take();

        if ( token.quoted || !token.text.equals(text) ) {
            throw error(token, "\"" + text + "\" expected");
        }
    }

    private static IOException error(Token token, String problem)
    {
        return new IOException("VRML line " + token.line + ": " + problem +
            ", found \"" + token.text + "\"");
    }

    //= Nodes and fields ====================================================

    private boolean nodeStarts()
    {
        Token token = peek(0);
        Token after = peek(1);

        if ( token == null || atomStarts() ) {
            return false;
        }
        return token.text.equals("DEF") || token.text.equals("USE") ||
            token.text.equals("NULL") ||
            (after != null && !after.quoted && after.text.equals("{"));
    }

    /** Adds the next node to the list, unless it is NULL. */
    private void addNode(ArrayList<? super _ReaderVrmlNode> nodes)
        throws IOException
    {
        Token token = take();
        _ReaderVrmlNode node;

        if ( token.quoted ) {
            throw error(token, "node expected");
        }
        switch ( token.text ) {
          case "NULL":
            return;
          case "DEF":
            String name = take().text;
            int count = nodes.size();
            addNode(nodes);
            if ( nodes.size() > count ) {
                definitions.put(name,
                    (_ReaderVrmlNode)nodes.get(nodes.size() - 1));
            }
            return;
          case "USE":
            Token use = take();
            node = definitions.get(use.text);
            if ( node == null ) {
                throw error(use, "USE of a name that DEF did not define");
            }
            nodes.add(node);
            return;
          default:
            node = new _ReaderVrmlNode(token.text);
            expect("{");
            while ( !nextIs("}") ) {
                readField(node);
            }
            take();
            nodes.add(node);
        }
    }

    private void readField(_ReaderVrmlNode node) throws IOException
    {
        if ( skipDeclaration() ) {
            return;
        }
        Token name = take();
        switch ( name.text ) {
          case "eventIn":
          case "eventOut":
            take();
            take();
            return;
          case "field":
          case "exposedField":
            take();
            node.setField(take().text, readValue());
            return;
          default:
            node.setField(name.text, readValue());
        }
    }

    private ArrayList<Object> readValue() throws IOException
    {
        ArrayList<Object> items = new ArrayList<Object>();

        if ( nextIs("[") ) {
            take();
            while ( !nextIs("]") ) {
                readItem(items);
            }
            take();
        }
        else if ( nodeStarts() ) {
            addNode(items);
        }
        else {
            do {
                readItem(items);
            } while ( atomStarts() );
        }
        return items;
    }

    private void readItem(ArrayList<Object> items) throws IOException
    {
        if ( nodeStarts() ) {
            addNode(items);
        }
        else if ( atomStarts() ) {
            items.add(take().text);
        }
        else {
            throw error(take(), "value expected");
        }
    }

    /** A number, a string, TRUE or FALSE. */
    private boolean atomStarts()
    {
        Token token = peek(0);

        if ( token == null ) {
            return false;
        }
        if ( token.quoted || BOOLEANS.contains(token.text) ) {
            return true;
        }
        char c = token.text.charAt(0);
        return Character.isDigit(c) || c == '-' || c == '+' || c == '.';
    }

    /** Skips a PROTO, EXTERNPROTO or ROUTE statement, if one is next. */
    private boolean skipDeclaration() throws IOException
    {
        if ( nextIs("ROUTE") ) {
            take();
            take();
            expect("TO");
            take();
            return true;
        }
        if ( nextIs("PROTO") ) {
            take();
            take();
            skipBlock("[", "]");
            skipBlock("{", "}");
            return true;
        }
        if ( nextIs("EXTERNPROTO") ) {
            take();
            take();
            skipBlock("[", "]");
            if ( nextIs("[") ) {
                skipBlock("[", "]");
            }
            else {
                take();
            }
            return true;
        }
        return false;
    }

    private void skipBlock(String open, String close) throws IOException
    {
        int depth = 1;

        expect(open);
        while ( depth > 0 ) {
            Token token = take();
            if ( !token.quoted && token.text.equals(open) ) {
                depth++;
            }
            else if ( !token.quoted && token.text.equals(close) ) {
                depth--;
            }
        }
    }
}
