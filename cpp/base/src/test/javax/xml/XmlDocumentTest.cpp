#include <cstdio>
#include <memory>
#include <string>

#include <gtest/gtest.h>

#include "java/io/File.h"
#include "java/io/TemporaryFile.h"
#include "java/util/ArrayList.txx"
#include "javax/xml/parsers/DocumentBuilder.h"
#include "javax/xml/transform/Transformer.h"
#include "org/w3c/dom/Document.h"
#include "org/w3c/dom/Element.h"
#include "org/w3c/dom/NamedNodeMap.h"
#include "org/w3c/dom/NodeList.h"

// The documents of `org.w3c.dom`, read by `javax.xml.parsers` and written by
// `javax.xml.transform`.

using javax::xml::parsers::DocumentBuilder;
using javax::xml::transform::Transformer;
using org::w3c::dom::Document;
using org::w3c::dom::Element;
using org::w3c::dom::Node;
using org::w3c::dom::NodeList;

namespace {

std::unique_ptr<Document>
parse(const char *text) {
    return std::unique_ptr<Document>(DocumentBuilder::parseText(text));
}

}

TEST(XmlDocumentTest, elementsAttributesAndTexts) {
    // Action
    const std::unique_ptr<Document> document = parse(
        "<?xml version='1.0'?>\n"
        "<!DOCTYPE root [ <!ELEMENT root (item)*> <!ENTITY e \"x\"> ]>\n"
        "<!-- <ignored/> -->\n"
        "<root name = 'a \"b\"' >\n"
        "  <item id=\"1\">one</item>\n"
        "  <group><item id=\"2\"/></group>\n"
        "</root>\n");

    // Assert
    ASSERT_NE(nullptr, document);
    const Element *root = document->getDocumentElement();
    EXPECT_STREQ("root", root->getTagName().c_str());
    EXPECT_STREQ("root", root->getLocalName()->c_str());
    EXPECT_STREQ("a \"b\"", root->getAttribute("name").c_str());
    EXPECT_STREQ("", root->getAttribute("other").c_str());
    EXPECT_FALSE(root->hasAttribute("other"));
    EXPECT_EQ(document.get(), root->getParentNode());
    EXPECT_EQ(nullptr, document->getParentNode());

    // Action
    // In document order and at any depth
    const NodeList items = document->getElementsByTagName("item");

    // Assert
    ASSERT_EQ(2, items.getLength());
    EXPECT_STREQ("1", static_cast<const Element *>(items.item(0))->getAttribute("id").c_str());
    EXPECT_STREQ("2", static_cast<const Element *>(items.item(1))->getAttribute("id").c_str());
    EXPECT_STREQ("one", items.item(0)->getTextContent().c_str());
    EXPECT_EQ(nullptr, items.item(1)->getFirstChild());
    EXPECT_EQ(nullptr, items.item(2));
    EXPECT_EQ(nullptr, items.item(-1));
    EXPECT_EQ(nullptr, items.item(0)->getFirstChild()->getLocalName());
}

TEST(XmlDocumentTest, entitiesAndSections) {
    // Action
    const std::unique_ptr<Document> document = parse(
        "<r a='&lt;&#65;&quot;'>&lt;&gt;&amp;&quot;&apos;|&#x41;&#233;&#x20AC;&#X1F600;|&other;|&<b/>"
        "<![CDATA[<c>&amp;</c>]]></r>");

    // Assert: the characters in UTF-8
    ASSERT_NE(nullptr, document);
    EXPECT_STREQ("<A\"", document->getDocumentElement()->getAttribute("a").c_str());
    EXPECT_STREQ("<>&\"'|A\xC3\xA9\xE2\x82\xAC\xF0\x9F\x98\x80|&other;|&<c>&amp;</c>",
        document->getDocumentElement()->getTextContent().c_str());
}

/// Java throws `SAXException`; C++ gives no document
TEST(XmlDocumentTest, wrongTextsAreRejected) {
    const char *texts[] = {
        "", "text", "<a>", "<a></b>", "</a>", "<a", "<a b", "<a b>", "<a b=c/>", "<a b='c", "<a =''/>", "< a/>",
        "<a></a", "<!-- a", "<![CDATA[a", "<!DOCTYPE a", "<?xml"};

    for ( const char *text : texts ) {
        // Action
        const std::unique_ptr<Document> document = parse(text);

        // Assert
        EXPECT_EQ(nullptr, document) << text;
    }
}

TEST(XmlDocumentTest, nodesAreModified) {
    // 1. Arrange
    const std::unique_ptr<Document> document(DocumentBuilder::newDocument());
    Element *root = document->createElement("root");
    EXPECT_EQ(nullptr, document->getDocumentElement());
    document->appendChild(root);

    // Action
    root->setAttribute("a", "1");
    root->setAttribute("a", "2");
    root->appendChild(document->createTextNode("old"));
    root->appendChild(document->createElement("child"));
    Node *text = root->getFirstChild();
    text->setTextContent("new");
    const std::string afterText = root->getTextContent().c_str();
    text->setNodeValue("newer");
    const std::string afterValue = root->getTextContent().c_str();
    root->setTextContent("only");
    document->normalizeDocument();

    // Assert
    EXPECT_EQ(root, document->getDocumentElement());
    EXPECT_EQ(1, root->getAttributes()->getLength());
    EXPECT_STREQ("2", root->getAttribute("a").c_str());
    EXPECT_EQ("new", afterText);
    EXPECT_EQ("newer", afterValue);
    EXPECT_EQ(1, root->getChildNodes().getLength());
    EXPECT_STREQ("only", root->getTextContent().c_str());
    EXPECT_EQ(nullptr, root->appendChild(nullptr));
}

TEST(XmlDocumentTest, writtenWithoutIndentation) {
    // 1. Arrange
    const std::unique_ptr<Document> document = parse("<r a='&lt;\"&amp;'><b/>1 &lt; 2 &gt; 0 &amp; \"c\"</r>");
    ASSERT_NE(nullptr, document);
    Transformer transformer;
    transformer.setOutputProperty("unknown", "ignored");
    transformer.setOutputProperty(Transformer::ENCODING, "ISO-8859-1");
    transformer.setOutputProperty(Transformer::DOCTYPE_SYSTEM, "r.dtd");

    // Action
    const java::String text = transformer.toXmlText(document.get());

    // Assert
    EXPECT_STREQ("<?xml version=\"1.0\" encoding=\"ISO-8859-1\" standalone=\"no\"?><!DOCTYPE r SYSTEM \"r.dtd\">"
        "<r a=\"&lt;&quot;&amp;\"><b/>1 &lt; 2 &gt; 0 &amp; \"c\"</r>", text.c_str());
}

TEST(XmlDocumentTest, writtenWithIndentation) {
    // 1. Arrange
    const std::unique_ptr<Document> document = parse("<r><b><c/></b><d>text</d></r>");
    ASSERT_NE(nullptr, document);
    Transformer transformer;
    transformer.setOutputProperty(Transformer::INDENT, "yes");
    transformer.setOutputProperty(Transformer::DOCTYPE_SYSTEM, "r.dtd");

    // Action
    const java::String text = transformer.toXmlText(document.get());

    // Assert
    EXPECT_STREQ("<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\"?>\n<!DOCTYPE r SYSTEM \"r.dtd\">\n"
        "<r>\n    <b>\n        <c/>\n    </b>\n    <d>text</d>\n</r>\n", text.c_str());
}

TEST(XmlDocumentTest, writtenAndReadFromAFile) {
    // 1. Arrange
    const TemporaryFile temporary;
    const java::File file(temporary.name());
    const std::unique_ptr<Document> document = parse("<r a='1'>text<b/></r>");
    ASSERT_NE(nullptr, document);
    const Transformer transformer;

    // Action
    const bool written = transformer.transform(document.get(), file);
    const std::unique_ptr<Document> read(DocumentBuilder::parse(file));

    // Assert
    EXPECT_TRUE(written);
    ASSERT_NE(nullptr, read);
    EXPECT_STREQ(transformer.toXmlText(document.get()).c_str(), transformer.toXmlText(read.get()).c_str());
    EXPECT_FALSE(transformer.transform(document.get(), java::File("/none/file.xml")));
    EXPECT_EQ(nullptr, DocumentBuilder::parse(java::File("/none/file.xml")));
}
