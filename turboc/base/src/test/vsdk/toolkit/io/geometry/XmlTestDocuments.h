#ifndef __XML_TEST_DOCUMENTS__
#define __XML_TEST_DOCUMENTS__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "javax/xml/parsers/DocumentBuilder.h"
#include "javax/xml/transform/Transformer.h"
#include "org/w3c/dom/Document.h"
#include "org/w3c/dom/Element.h"

// The documents of a test, deleted with it, as the ones of the scene editor:
// the XML persistence tests write elements and parse texts in them.
class XmlTestDocuments {
  private:
    ArrayList<Document*> documents;

  public:
    ~XmlTestDocuments()
    {
        long int i;
        for ( i = 0; i < documents.size(); i++ ) {
            delete documents.get(i);
        }
    }

    Document* newDocument()
    {
        Document* document = DocumentBuilder::newDocument();
        documents.add(document);
        return document;
    }

    // The root element of the text, or null if it is not well formed.
    Element* parse(const char* text)
    {
        Document* document = DocumentBuilder::parseText(text);
        if ( document == NULL ) {
            return NULL;
        }
        documents.add(document);
        return document->getDocumentElement();
    }

    // The element, of the document, written as an indented XML file, as the
    // scene editor does, and parsed back.
    Element* throughIndentedText(Element* element, Document* document)
    {
        document->appendChild(element);
        Transformer transformer;
        transformer.setOutputProperty(Transformer::INDENT, "yes");
        String text = transformer.toXmlText(document);
        if ( text.indexOf('\n') < 0 ) {
            return NULL;
        }
        return parse(text.c_str());
    }
};

#endif
