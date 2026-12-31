#include <cstdio>

#include "java/util/ArrayList.txx"
#include "javax/xml/parsers/DocumentBuilder.h"
#include "org/w3c/dom/Document.h"
#include "org/w3c/dom/Element.h"

namespace javax {
namespace xml {
namespace parsers {

namespace {

class XmlTextParser {
private:
    /// BORROW: text of the caller; valid during the parse; never deleted here.
    const java::String& text;
    int position;
    int length;
    bool failed;

    bool atEnd() const
    {
        return position >= length;
    }

    char current() const
    {
        return atEnd() ? '\0' : text.charAt(position);
    }

    /// BORROW: `tokenRef`: valid during the call; never deleted here.
    bool startsWithAt(const char* tokenRef) const
    {
        int i;
        for ( i = 0; tokenRef[i] != '\0'; i++ ) {
            if ( position + i >= length || text.charAt(position + i) != tokenRef[i] ) {
                return false;
            }
        }
        return true;
    }

    static bool isSpace(char c)
    {
        return c == ' ' || c == '\t' || c == '\n' || c == '\r';
    }

    static bool isNameChar(char c)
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
    bool skipPast(const char* tokenRef)
    {
        while ( !atEnd() ) {
            if ( startsWithAt(tokenRef) ) {
                int i;
                for ( i = 0; tokenRef[i] != '\0'; i++ ) {
                    position++;
                }
                return true;
            }
            position++;
        }
        failed = true;
        return false;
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
        failed = true;
    }

    java::String readName()
    {
        java::String name;
        char buffer[2] = {'\0', '\0'};
        while ( !atEnd() && isNameChar(current()) ) {
            buffer[0] = current();
            name += buffer;
            position++;
        }
        return name;
    }

    static void appendCodePoint(java::String& out, unsigned long cp)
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

    /**
    @param digits what follows "#" in a reference to a character
    @return the character, or 0 when XML does not allow it
    */
    static unsigned long readReference(const java::String& digits)
    {
        const bool isHexadecimal = digits.startsWith("x") || digits.startsWith("X");
        const unsigned long radix = isHexadecimal ? 16 : 10;
        unsigned long cp = 0;
        int i;
        for ( i = isHexadecimal ? 1 : 0; i < digits.length(); i++ ) {
            const char c = digits.charAt(i);
            unsigned long digit = radix;
            if ( c >= '0' && c <= '9' ) {
                digit = (unsigned long)(c - '0');
            }
            else if ( c >= 'a' && c <= 'f' ) {
                digit = (unsigned long)(c - 'a' + 10);
            }
            else if ( c >= 'A' && c <= 'F' ) {
                digit = (unsigned long)(c - 'A' + 10);
            }
            if ( digit >= radix || cp > 0x10FFFF ) {
                return 0;
            }
            cp = cp * radix + digit;
        }
        const bool isAllowed = cp == 0x9 || cp == 0xA || cp == 0xD || (cp >= 0x20 && cp <= 0xD7FF) ||
            (cp >= 0xE000 && cp <= 0xFFFD) || (cp >= 0x10000 && cp <= 0x10FFFF);
        return isAllowed ? cp : 0;
    }

    /**
    @param inAttribute true for the value of an attribute, where the line ends
    and tabs that are not references are blanks
    */
    java::String decodeEntities(const java::String& raw, bool inAttribute)
    {
        java::String out;
        char buffer[2] = {'\0', '\0'};
        int i = 0;
        int n = raw.length();
        while ( i < n ) {
            char c = raw.charAt(i);
            if ( c != '&' ) {
                buffer[0] = inAttribute && isSpace(c) ? ' ' : c;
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
            java::String entity = raw.substring(i + 1, end);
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
            else if ( entity.startsWith("#") ) {
                const unsigned long cp = readReference(entity.substring(1));
                if ( cp == 0 ) {
                    failed = true;
                    return out;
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

    static bool isWhitespaceOnly(const java::String& s)
    {
        int i;
        for ( i = 0; i < s.length(); i++ ) {
            if ( !isSpace(s.charAt(i)) ) {
                return false;
            }
        }
        return true;
    }

    /// BORROW: `parentRef`: valid during the call; never deleted here.
    void addText(org::w3c::dom::Node* parentRef, const java::String& raw,
                 bool decode)
    {
        if ( parentRef == nullptr || isWhitespaceOnly(raw) ) {
            return;
        }
        /// OWN: handed to list `children`, returned to the caller.
        org::w3c::dom::Node* textNode = new org::w3c::dom::Node(
            org::w3c::dom::Node::TEXT_NODE, "#text",
            decode ? decodeEntities(raw, false) : raw);
        parentRef->appendChild(textNode);
    }

    /// BORROW: `elementRef`, `selfClosingRef`: valid during the call; never deleted here.
    bool parseAttributes(org::w3c::dom::Element* elementRef, bool* selfClosingRef)
    {
        while ( true ) {
            skipSpaces();
            if ( atEnd() ) {
                failed = true;
                return false;
            }
            if ( startsWithAt("/>") ) {
                position += 2;
                *selfClosingRef = true;
                return true;
            }
            if ( current() == '>' ) {
                position++;
                *selfClosingRef = false;
                return true;
            }
            java::String name = readName();
            if ( name.isEmpty() ) {
                failed = true;
                return false;
            }
            skipSpaces();
            if ( current() != '=' ) {
                failed = true;
                return false;
            }
            position++;
            skipSpaces();
            char quote = current();
            if ( quote != '"' && quote != '\'' ) {
                failed = true;
                return false;
            }
            position++;
            int start = position;
            while ( !atEnd() && current() != quote ) {
                position++;
            }
            if ( atEnd() ) {
                failed = true;
                return false;
            }
            elementRef->setAttribute(name,
                decodeEntities(text.substring(start, position), true));
            position++;
        }
    }

public:
    explicit XmlTextParser(const java::String& text)
        : text(text), position(0), length(text.length()), failed(false)
    {
    }

    /// OWN (return): new document, or null when it can not be read; the caller deletes it.
    org::w3c::dom::Document* parse()
    {
        /// OWN: deleted in this function, returned to the caller.
        org::w3c::dom::Document* document = new org::w3c::dom::Document();
        java::ArrayList<org::w3c::dom::Node*> stack;
        /// BORROW: node of the document being read, which owns it; valid in this function; never
        /// deleted here.
        org::w3c::dom::Node* parentRef = document;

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
                            false);
                }
            }
            else if ( startsWithAt("<!") ) {
                skipDoctype();
            }
            else if ( startsWithAt("</") ) {
                position += 2;
                java::String name = readName();
                skipSpaces();
                if ( current() != '>' || stack.size() == 0 ||
                     !stack.get(stack.size() - 1)->getNodeName().equals(name) ) {
                    failed = true;
                    break;
                }
                position++;
                stack.remove((long)(stack.size() - 1));
                parentRef = stack.size() == 0 ?
                    static_cast<org::w3c::dom::Node*>(document) :
                    stack.get(stack.size() - 1);
            }
            else if ( current() == '<' ) {
                position++;
                java::String name = readName();
                if ( name.isEmpty() ) {
                    failed = true;
                    break;
                }
                /// OWN: handed to list `children`, handed to list `stack`, returned to the caller.
                org::w3c::dom::Element* element =
                    new org::w3c::dom::Element(name);
                parentRef->appendChild(element);
                bool selfClosing = false;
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
                    addText(parentRef, text.substring(start, position), true);
                }
            }
        }

        if ( failed || stack.size() != 0 ||
             document->getDocumentElement() == nullptr ) {
            delete document;
            return nullptr;
        }
        return document;
    }
};

}

org::w3c::dom::Document* DocumentBuilder::newDocument()
{
    return new org::w3c::dom::Document();
}

org::w3c::dom::Document* DocumentBuilder::parseText(const java::String& text)
{
    // As XML asks for, the ends of the lines are only "\n"
    const java::String lines = text.replace("\r\n", "\n").replace("\r", "\n");
    XmlTextParser parser(lines);
    return parser.parse();
}

org::w3c::dom::Document* DocumentBuilder::parse(const java::File& file)
{
    /// BORROW: result of `fopen`; valid in this function; never deleted here.
    FILE* fdRef = std::fopen(file.getPath().c_str(), "rb");
    if ( fdRef == nullptr ) {
        return nullptr;
    }
    java::ArrayList<char> bytes;
    char buffer[4096];
    size_t n;
    while ( (n = std::fread(buffer, 1, sizeof(buffer), fdRef)) > 0 ) {
        size_t i;
        for ( i = 0; i < n; i++ ) {
            bytes.add(buffer[i]);
        }
    }
    std::fclose(fdRef);
    bytes.add('\0');
    return parseText(java::String(&bytes.get(0)));
}

}
}
}
