#ifndef __JVX_XML_TRNSFRM_TRNSFRMR__
#define __JVX_XML_TRNSFRM_TRNSFRMR__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/File.h"
#include "java/lang/String.h"

class Document;


/**
Minimal emulation of an identity `javax.xml.transform.Transformer` that
serializes a DOM document into an XML file. Supported output properties are
the ones of `OutputKeys`: `doctype-system`, `indent` and `encoding`.
*/
class Transformer {
private:
    String doctypeSystem;
    BOOLEAN indent;
    String encoding;

public:
    /// BORROW: string constant; never deleted.
    static const char* const DOCTYPE_SYSTEM;
    /// BORROW: string constant; never deleted.
    static const char* const INDENT;
    /// BORROW: string constant; never deleted.
    static const char* const ENCODING;

    Transformer();

    void setOutputProperty(const String& name,
                           const String& value);

    /**
    @param documentRef document to serialize
    @return XML text of the document
    */
    /// BORROW: `documentRef`: valid during the call; never deleted here.
    String toXmlText(const Document* documentRef) const;

    /**
    @param documentRef document to serialize
    @param file output file
    @return true on success
    */
    /// BORROW: `documentRef`: valid during the call; never deleted here.
    BOOLEAN transform(const Document* documentRef,
                   const File& file) const;
};


#endif
