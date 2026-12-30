#include <stdio.h>
#include <stdlib.h>

#include "java/io/File.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "javax/xml/parsers/DocumentBuilder.h"
#include "org/w3c/dom/Document.h"
#include "org/w3c/dom/Element.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"



class XmlTextParser {
private:
/// BORROW: text of the caller; valid during the parse; never deleted here.
const String& text;
int position;
int length;
BOOLEAN failed;

BOOLEAN atEnd() const
{
    return position >= length;
}

char current() const
{
    return atEnd() ? '\0' : text.charAt(position);
}

/// BORROW: `tokenRef`: valid during the call; never deleted here.
BOOLEAN startsWithAt(const char* tokenRef) const
{
    int i;
    for ( i = 0; tokenRef[i] != '\0'; i++ ) {
        if ( position + i >= length || text.charAt(position + i) != tokenRef[i] ) {
            return FALSE;
        }
    }
    return TRUE;
}

static BOOLEAN isSpace(char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

static BOOLEAN isNameChar(char c)
{
    return !isSpace(c) && c != '\0' && c != '=' && c != '>' &&
        c != '/' && c != '<' && c != '"' && c != '\'';
}

void skipSpaces()
{
    while ( !atEnd() && isSpace(current()) ) {
        position++;
    }
}

/// BORROW: `tokenRef`: valid during the call; never deleted here.
BOOLEAN skipPast(const char* tokenRef)
{
    while ( !atEnd() ) {
        if ( startsWithAt(tokenRef) ) {
            int i;
            for ( i = 0; tokenRef[i] != '\0'; i++ ) {
                position++;
            }
            return TRUE;
        }
        position++;
    }
    failed = TRUE;
    return FALSE;
}

void skipDoctype()
{
    // Skips "<!DOCTYPE ... >", including an optional internal subset.
    int depth = 0;
    while ( !atEnd() ) {
        char c = current();
        position++;
        if ( c == '[' ) {
            depth++;
        }
        else if ( c == ']' ) {
            depth--;
        }
        else if ( c == '>' && depth <= 0 ) {
            return;
        }
    }
    failed = TRUE;
}

String readName()
{
    String name;
    char buffer[2] = {'\0', '\0'};
    while ( !atEnd() && isNameChar(current()) ) {
        buffer[0] = current();
        name += buffer;
        position++;
    }
    return name;
}

static void appendCodePoint(String& out, unsigned long cp)
{
    char buffer[5] = {'\0', '\0', '\0', '\0', '\0'};
    if ( cp < 0x80 ) {
        buffer[0] = (char)cp;
    }
    else if ( cp < 0x800 ) {
        buffer[0] = (char)(0xC0 | (cp >> 6));
        buffer[1] = (char)(0x80 | (cp & 0x3F));
    }
    else if ( cp < 0x10000 ) {
        buffer[0] = (char)(0xE0 | (cp >> 12));
        buffer[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
        buffer[2] = (char)(0x80 | (cp & 0x3F));
    }
    else {
        buffer[0] = (char)(0xF0 | (cp >> 18));
        buffer[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
        buffer[2] = (char)(0x80 | ((cp >> 6) & 0x3F));
        buffer[3] = (char)(0x80 | (cp & 0x3F));
    }
    out += buffer;
}

static String decodeEntities(const String& raw)
{
    String out;
    char buffer[2] = {'\0', '\0'};
    int i = 0;
    int n = raw.length();
    while ( i < n ) {
        char c = raw.charAt(i);
        if ( c != '&' ) {
            buffer[0] = c;
            out += buffer;
            i++;
            continue;
        }
        int end = raw.indexOf(';', i);
        if ( end < 0 ) {
            buffer[0] = c;
            out += buffer;
            i++;
            continue;
        }
        String entity = raw.substring(i + 1, end);
        if ( entity.equals("lt") ) {
            out += "<";
        }
        else if ( entity.equals("gt") ) {
            out += ">";
        }
        else if ( entity.equals("amp") ) {
            out += "&";
        }
        else if ( entity.equals("quot") ) {
            out += "\"";
        }
        else if ( entity.equals("apos") ) {
            out += "'";
        }
        else if ( entity.length() > 1 && entity.charAt(0) == '#' ) {
            unsigned long cp;
            if ( entity.charAt(1) == 'x' || entity.charAt(1) == 'X' ) {
                cp = strtoul(entity.c_str() + 2, NULL, 16);
            }
            else {
                cp = strtoul(entity.c_str() + 1, NULL, 10);
            }
            appendCodePoint(out, cp);
        }
        else {
            out += raw.substring(i, end + 1);
        }
        i = end + 1;
    }
    return out;
}

static BOOLEAN isWhitespaceOnly(const String& s)
{
    int i;
    for ( i = 0; i < s.length(); i++ ) {
        if ( !isSpace(s.charAt(i)) ) {
            return FALSE;
        }
    }
    return TRUE;
}

/// BORROW: `parentRef`: valid during the call; never deleted here.
void addText(Node* parentRef, const String& raw,
             BOOLEAN decode)
{
    if ( parentRef == NULL || isWhitespaceOnly(raw) ) {
        return;
    }
    String decoded = raw;
    if ( decode ) decoded = decodeEntities(raw);
    /// OWN: handed to list `children`, returned to the caller.
    Node* textNode = new Node(Node::TEXT_NODE, "#text", decoded);
    parentRef->appendChild(textNode);
}

/// BORROW: `elementRef`, `selfClosingRef`: valid during the call; never deleted here.
BOOLEAN parseAttributes(Element* elementRef, BOOLEAN* selfClosingRef)
{
    while ( TRUE ) {
        skipSpaces();
        if ( atEnd() ) {
            failed = TRUE;
            return FALSE;
        }
        if ( startsWithAt("/>") ) {
            position += 2;
            *selfClosingRef = TRUE;
            return TRUE;
        }
        if ( current() == '>' ) {
            position++;
            *selfClosingRef = FALSE;
            return TRUE;
        }
        String name = readName();
        if ( name.isEmpty() ) {
            failed = TRUE;
            return FALSE;
        }
        skipSpaces();
        if ( current() != '=' ) {
            failed = TRUE;
            return FALSE;
        }
        position++;
        skipSpaces();
        char quote = current();
        if ( quote != '"' && quote != '\'' ) {
            failed = TRUE;
            return FALSE;
        }
        position++;
        int start = position;
        while ( !atEnd() && current() != quote ) {
            position++;
        }
        if ( atEnd() ) {
            failed = TRUE;
            return FALSE;
        }
        elementRef->setAttribute(name,
            decodeEntities(text.substring(start, position)));
        position++;
    }
}

public:
explicit XmlTextParser(const String& text)
    : text(text), position(0), length(text.length()), failed(FALSE)
{
}

/// OWN (return): new document, or null when it can not be read; the caller deletes it.
Document* parse()
{
    /// OWN: deleted in this function, returned to the caller.
    Document* document = new Document();
    ArrayList<Node*> stack;
    /// BORROW: node of the document being read, which owns it; valid in this function; never
    /// deleted here.
    Node* parentRef = document;

    while ( !atEnd() && !failed ) {
        if ( startsWithAt("<?") ) {
            skipPast("?>");
        }
        else if ( startsWithAt("<!--") ) {
            skipPast("-->");
        }
        else if ( startsWithAt("<![CDATA[") ) {
            position += 9;
            int start = position;
            if ( skipPast("]]>") ) {
                addText(parentRef, text.substring(start, position - 3),
                        FALSE);
            }
        }
        else if ( startsWithAt("<!") ) {
            skipDoctype();
        }
        else if ( startsWithAt("</") ) {
            position += 2;
            String name = readName();
            skipSpaces();
            if ( current() != '>' || stack.size() == 0 ||
                 !stack.get(stack.size() - 1)->getNodeName().equals(name) ) {
                failed = TRUE;
                break;
            }
            position++;
            stack.remove((long)(stack.size() - 1));
            parentRef = stack.size() == 0 ?
                ((Node*)(document)) :
                stack.get(stack.size() - 1);
        }
        else if ( current() == '<' ) {
            position++;
            String name = readName();
            if ( name.isEmpty() ) {
                failed = TRUE;
                break;
            }
            /// OWN: handed to list `children`, handed to list `stack`, returned to the caller.
            Element* element =
                new Element(name);
            parentRef->appendChild(element);
            BOOLEAN selfClosing = FALSE;
            if ( !parseAttributes(element, &selfClosing) ) {
                break;
            }
            if ( !selfClosing ) {
                stack.add(element);
                parentRef = element;
            }
        }
        else {
            int start = position;
            while ( !atEnd() && current() != '<' ) {
                position++;
            }
            if ( parentRef != document ) {
                addText(parentRef, text.substring(start, position), TRUE);
            }
        }
    }

    if ( failed || stack.size() != 0 ||
         document->getDocumentElement() == NULL ) {
        delete document;
        return NULL;
    }
    return document;
}
};


Document* DocumentBuilder::newDocument()
{
return new Document();
}

Document* DocumentBuilder::parseText(const String& text)
{
XmlTextParser parser(text);
return parser.parse();
}

Document* DocumentBuilder::parse(const File& file)
{
const String platformName = File::toPlatformName(file.getPath());
/// BORROW: result of `fopen`; valid in this function; never deleted here.
FILE* fdRef = fopen(platformName.c_str(), "rb");
if ( fdRef == NULL ) {
    return NULL;
}
ArrayList<char> bytes;
char buffer[4096];
size_t n;
while ( (n = fread(buffer, 1, sizeof(buffer), fdRef)) > 0 ) {
    size_t i;
    for ( i = 0; i < n; i++ ) {
        bytes.add(buffer[i]);
    }
}
fclose(fdRef);
bytes.add('\0');
return parseText(String(ArrayListStorage<char>::data(bytes)));
}

