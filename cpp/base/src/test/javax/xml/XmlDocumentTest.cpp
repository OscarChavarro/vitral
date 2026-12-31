#include <unistd.h>
#include <cstring>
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
        "<r a='&lt;&#65;&quot;'>&lt;&gt;&amp;&quot;&apos;|&#x41;&#233;&#x20AC;&#x1F600;|&other;|&<b/>"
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

TEST(XmlDocumentTest, referencesToCharactersThatXmlDoesNotHaveAreRejected) {
    for ( const char *reference : {"&#0;", "&#x110000;", "&#xD800;", "&#xFFFE;", "&#;", "&#x;", "&#12a;", "&#xg;",
              "&#-5;", "&#x0x41;", "&#65z;", "&#99999999999999999999;", "&#1;"} ) {
        const std::string text = std::string("<r>") + reference + "</r>";
        const std::string attribute = std::string("<r a='") + reference + "'/>";
        EXPECT_EQ(nullptr, parse(text.c_str())) << reference;
        EXPECT_EQ(nullptr, parse(attribute.c_str())) << reference;
    }
    EXPECT_STREQ("\t|\xC3\xA9|\xC3\xAB", parse("<r>&#9;|&#xe9;|&#xEB;</r>")->getDocumentElement()->getTextContent().c_str());
}

/// As XML asks for: in the attributes, only the references give them
TEST(XmlDocumentTest, endsOfLines) {
    const std::unique_ptr<Document> document = parse("<r a='1\n2\t3\r\n4&#10;5&#13;'>x\r\ny\rz&#13;</r>");
    ASSERT_NE(nullptr, document);
    EXPECT_STREQ("1 2 3 4\n5\r", document->getDocumentElement()->getAttribute("a").c_str());
    EXPECT_STREQ("x\ny\nz\r", document->getDocumentElement()->getTextContent().c_str());
}

TEST(XmlDocumentTest, endsOfLinesAreWrittenToBeReadAgain) {
    // Arrange
    const std::unique_ptr<Document> document(DocumentBuilder::newDocument());
    Element *root = document->createElement("r");
    document->appendChild(root);
    root->setAttribute("a", "1\n2\t3\r'>\"");
    root->appendChild(document->createTextNode("x\r\n>\""));

    // Action
    const java::String text = Transformer().toXmlText(document.get());
    const std::unique_ptr<Document> read(DocumentBuilder::parseText(text));

    // Assert
    EXPECT_NE(nullptr, std::strstr(text.c_str(), "<r a=\"1&#10;2&#9;3&#13;'&gt;&quot;\">x&#13;\n&gt;\"</r>"));
    ASSERT_NE(nullptr, read);
    EXPECT_STREQ("1\n2\t3\r'>\"", read->getDocumentElement()->getAttribute("a").c_str());
    EXPECT_STREQ("x\r\n>\"", read->getDocumentElement()->getTextContent().c_str());
}

TEST(XmlDocumentTest, emptyListsAndTexts) {
    // Arrange
    const std::unique_ptr<Document> document = parse("<r a='1'>text<b/></r>");
    ASSERT_NE(nullptr, document);
    Element *root = document->getDocumentElement();

    // Action
    root->setTextContent("");

    // Assert
    EXPECT_EQ(nullptr, root->getFirstChild());
    EXPECT_EQ(0, root->getChildNodes().getLength());
    EXPECT_EQ(0, NodeList().getLength());
    EXPECT_EQ(nullptr, NodeList().item(0));
    EXPECT_STREQ("a", root->getAttributes()->item(0)->getNodeName().c_str());
    EXPECT_EQ(nullptr, root->getAttributes()->item(1));
    EXPECT_EQ(nullptr, root->getAttributes()->item(-1));
}

/// C++ port: only elements and texts are written
TEST(XmlDocumentTest, nodesOfOtherTypesAreNotWritten) {
    const std::unique_ptr<Document> document = parse("<r/>");
    ASSERT_NE(nullptr, document);
    document->getDocumentElement()->appendChild(new Node(8, "#comment", "c"));
    const std::string text = Transformer().toXmlText(document.get()).c_str();
    EXPECT_EQ(std::string::npos, text.find("c-"));
    EXPECT_NE(std::string::npos, text.find("<r></r>") == std::string::npos ? text.find("<r/>") : text.find("<r></r>"));
}

TEST(XmlDocumentTest, aFullDeviceIsNotWritten) {
    const std::unique_ptr<Document> document = parse("<r/>");
    ASSERT_NE(nullptr, document);
    if ( access("/dev/full", W_OK) != 0 ) {
        GTEST_SKIP() << "/dev/full is not available";
    }
    EXPECT_FALSE(Transformer().transform(document.get(), java::File("/dev/full")));
}
