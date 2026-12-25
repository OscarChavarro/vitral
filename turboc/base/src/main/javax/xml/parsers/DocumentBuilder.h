#ifndef __JVX_XML_PRSRS_DCMNT_BLDR__
#define __JVX_XML_PRSRS_DCMNT_BLDR__

#include "java/io/File.h"
#include "java/lang/String.h"

class Document;


/**
Minimal emulation of `javax.xml.parsers.DocumentBuilder`: a small non
validating XML parser, enough for Vitral XML persistence files. It supports
elements, attributes, text, character/entity references, comments,
processing instructions, CDATA sections and a skipped DOCTYPE declaration.
Whitespace-only text nodes are not kept in the tree.
*/
class DocumentBuilder {
public:
    /**
    @return a new empty document, owned by the caller
    */
    /// OWN (return): new object; the caller deletes it.
    static Document* newDocument();

    /**
    @param file XML file to read
    @return a new document owned by the caller, or null if the file could
    not be read or is not well formed
    */
    /// OWN (return): new document, or null when it can not be read; the caller deletes it.
    static Document* parse(const File& file);

    /**
    @param text XML text
    @return a new document owned by the caller, or null if the text is not
    well formed
    */
    /// OWN (return): new document, or null when it can not be read; the caller deletes it.
    static Document* parseText(const String& text);
};


#endif
