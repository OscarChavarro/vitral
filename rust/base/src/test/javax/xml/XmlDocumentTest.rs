use vitral_base::java::io::File;
use vitral_base::javax::xml::parsers::DocumentBuilder;
use vitral_base::javax::xml::transform::Transformer;
use vitral_base::org::w3c::dom::{Document, Node};

// The documents of `org.w3c.dom`, read by `javax.xml.parsers` and written by
// `javax.xml.transform`.

fn parse(text: &str) -> Document {
    DocumentBuilder::parseText(text).unwrap()
}

#[test]
fn elementsAttributesAndTexts() {
    // Act
    let document = parse(concat!(
        "<?xml version='1.0'?>\n",
        "<!DOCTYPE root [ <!ELEMENT root (item)*> <!ENTITY e \"x\"> ]>\n",
        "<!-- <ignored/> -->\n",
        "<root name = 'a \"b\"' >\n",
        "  <item id=\"1\">one</item>\n",
        "  <group><item id=\"2\"/></group>\n",
        "</root>\n"
    ));

    // Assert
    let root = document.getDocumentElement().unwrap();
    assert_eq!("root", *root.getTagName());
    assert_eq!("root", *root.getLocalName().unwrap());
    assert_eq!("a \"b\"", root.getAttribute("name"));
    assert_eq!("", root.getAttribute("other"));
    assert!(!root.hasAttribute("other"));
    assert_eq!(*document, root.getParentNode().unwrap());
    assert!(document.getParentNode().is_none());

    // Act: in document order and at any depth
    let items = document.getElementsByTagName("item");

    // Assert
    assert_eq!(2, items.getLength());
    let first = items.item(0).unwrap();
    let second = items.item(1).unwrap();
    assert_eq!("1", first._asElement().unwrap().getAttribute("id"));
    assert_eq!("2", second._asElement().unwrap().getAttribute("id"));
    assert_eq!("one", first.getTextContent());
    assert!(second.getFirstChild().is_none());
    assert!(items.item(2).is_none());
    assert!(items.item(-1).is_none());
    let text = first.getFirstChild().unwrap();
    assert!(text.getLocalName().is_none());
    assert!(text._asElement().is_none());
}

#[test]
fn entitiesAndSections() {
    // Act
    let document = parse(concat!(
        "<r a='&lt;&#65;&quot;'>&lt;&gt;&amp;&quot;&apos;|&#x41;&#233;&#x20AC;&#X1F600;|&other;|&<b/>",
        "<![CDATA[<c>&amp;</c>]]></r>"
    ));

    // Assert
    let root = document.getDocumentElement().unwrap();
    assert_eq!("<A\"", root.getAttribute("a"));
    assert_eq!(
        "<>&\"'|A\u{e9}\u{20ac}\u{1f600}|&other;|&<c>&amp;</c>",
        root.getTextContent()
    );
}

/// Java throws `SAXException`; this port gives no document.
#[test]
fn wrongTextsAreRejected() {
    let texts = [
        "",
        "text",
        "<a>",
        "<a></b>",
        "</a>",
        "<a",
        "<a b",
        "<a b>",
        "<a b=c/>",
        "<a b='c",
        "<a =''/>",
        "< a/>",
        "<a></a",
        "<!-- a",
        "<![CDATA[a",
        "<!DOCTYPE a",
        "<?xml",
        // References that are not a character of XML
        "<a>&#;</a>",
        "<a>&#x;</a>",
        "<a>&#0;</a>",
        "<a>&#-5;</a>",
        "<a>&#+65;</a>",
        "<a>&# 65;</a>",
        "<a>&#x0x41;</a>",
        "<a>&#xD800;</a>",
        "<a>&#xFFFE;</a>",
        "<a>&#x110000;</a>",
        "<a>&#99999999999999999999999;</a>",
        "<a b='&#65z;'/>",
    ];
    for text in texts {
        assert!(DocumentBuilder::parseText(text).is_none(), "{text}");
    }
}

#[test]
fn nodesAreModified() {
    // Arrange
    let document = DocumentBuilder::newDocument();
    let root = document.createElement("root");
    assert!(document.getDocumentElement().is_none());
    document.appendChild(&root);

    // Act
    root.setAttribute("a", "1");
    root.setAttribute("a", "2");
    root.appendChild(document.createTextNode("old"));
    root.appendChild(document.createElement("child"));
    let text = root.getFirstChild().unwrap();
    text.setTextContent("new");
    let afterText = root.getTextContent();
    text.setNodeValue("newer");
    let afterValue = root.getTextContent();
    root.setTextContent("only");
    document.normalizeDocument();

    // Assert
    assert_eq!(root, document.getDocumentElement().unwrap());
    assert_eq!(1, root.getAttributes().unwrap().getLength());
    assert_eq!("2", root.getAttribute("a"));
    assert_eq!("new", afterText);
    assert_eq!("newer", afterValue);
    assert_eq!(1, root.getChildNodes().getLength());
    assert_eq!("only", root.getTextContent());
    assert!(text.getParentNode().is_none());
}

#[test]
fn given_aDocument_when_onlyAChildRemains_then_itHasNoParent() {
    let document = parse("<r><a>text</a></r>");
    let root = document.getDocumentElement().unwrap();
    assert!(root.getParentNode().is_some());

    drop(document);

    assert!(root.getParentNode().is_none());
    assert_eq!("text", root.getTextContent());
}

#[test]
fn given_anAttribute_when_itIsAsked_then_itIsANodeOfItsElement() {
    let document = parse("<r a='1' b='2'/>");
    let root = document.getDocumentElement().unwrap();
    let attributes = root.getAttributes().unwrap();

    let attribute = attributes.getNamedItem("b").unwrap();

    assert_eq!(Node::ATTRIBUTE_NODE, attribute.getNodeType());
    assert_eq!("b", *attribute.getLocalName().unwrap());
    assert_eq!("2", attribute.getTextContent());
    assert_eq!(*root, attribute.getParentNode().unwrap());
    assert!(attributes.getNamedItem("c").is_none());
    assert!(attributes.item(2).is_none());
    assert!(document.getAttributes().is_none());
}

#[test]
fn writtenWithoutIndentation() {
    // Arrange
    let document = parse("<r a='&lt;\"&amp;'><b/>1 &lt; 2 &gt; 0 &amp; \"c\"</r>");
    let mut transformer = Transformer::new();
    transformer.setOutputProperty("unknown", "ignored");
    transformer.setOutputProperty(Transformer::ENCODING, "ISO-8859-1");
    transformer.setOutputProperty(Transformer::DOCTYPE_SYSTEM, "r.dtd");

    // Act
    let text = transformer.toXmlText(&document);

    // Assert
    assert_eq!(
        concat!(
            "<?xml version=\"1.0\" encoding=\"ISO-8859-1\" standalone=\"no\"?><!DOCTYPE r SYSTEM \"r.dtd\">",
            "<r a=\"&lt;&quot;&amp;\"><b/>1 &lt; 2 &gt; 0 &amp; \"c\"</r>"
        ),
        text
    );
}

#[test]
fn writtenWithIndentation() {
    // Arrange
    let document = parse("<r><b><c/></b><d>text</d></r>");
    let mut transformer = Transformer::new();
    transformer.setOutputProperty(Transformer::INDENT, "yes");
    transformer.setOutputProperty(Transformer::DOCTYPE_SYSTEM, "r.dtd");

    // Act
    let text = transformer.toXmlText(&document);

    // Assert
    assert_eq!(
        concat!(
            "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\"?>\n<!DOCTYPE r SYSTEM \"r.dtd\">\n",
            "<r>\n    <b>\n        <c/>\n    </b>\n    <d>text</d>\n</r>\n"
        ),
        text
    );
}

#[test]
fn writtenAndReadFromAFile() {
    // Arrange
    let path = std::env::temp_dir().join(format!("vitral-XmlDocumentTest-{}.xml", std::process::id()));
    let file = File::new(path.to_str().unwrap());
    let document = parse("<r a='1'>text<b/></r>");
    let transformer = Transformer::new();

    // Act
    let written = transformer.transform(&document, &file);
    let read = DocumentBuilder::parse(&file);
    std::fs::remove_file(&path).unwrap();

    // Assert
    assert!(written);
    assert_eq!(transformer.toXmlText(&document), transformer.toXmlText(&read.unwrap()));
    let missing = File::new("/none/file.xml");
    assert!(!transformer.transform(&document, &missing));
    assert!(DocumentBuilder::parse(&missing).is_none());
}

/// As XML asks for: in the attributes, only the references give them.
#[test]
fn endsOfLines() {
    let document = parse("<r a='1\n2\t3\r\n4&#10;5&#13;'>x\r\ny\rz&#13;<![CDATA[\r\n\t.]]></r>");
    let root = document.getDocumentElement().unwrap();
    assert_eq!("1 2 3 4\n5\r", root.getAttribute("a"));
    assert_eq!("x\ny\nz\r\n\t.", root.getTextContent());
}

#[test]
fn endsOfLinesAreWrittenToBeReadAgain() {
    // Arrange
    let document = Document::default();
    let root = document.createElement("r");
    document.appendChild(&root);
    root.setAttribute("a", "1\n2\t3\r'>\"");
    root.appendChild(document.createTextNode("x\r\n>\""));

    // Act
    let text = Transformer::new().toXmlText(&document);
    let read = DocumentBuilder::parseText(&text).unwrap();

    // Assert
    assert!(
        text.endsWith("<r a=\"1&#10;2&#9;3&#13;'&gt;&quot;\">x&#13;\n&gt;\"</r>"),
        "{text}"
    );
    let root = read.getDocumentElement().unwrap();
    assert_eq!("1\n2\t3\r'>\"", root.getAttribute("a"));
    assert_eq!("x\r\n>\"", root.getTextContent());
}

#[test]
fn anEmptyTextLeavesNoChildren() {
    let document = parse("<r a='1'>text<b/></r>");
    let root = document.getDocumentElement().unwrap();

    root.setTextContent("");

    assert!(root.getFirstChild().is_none());
    assert_eq!(0, root.getChildNodes().getLength());
}

#[test]
fn aFullDeviceIsNotWritten() {
    if std::path::Path::new("/dev/full").exists() {
        assert!(!Transformer::new().transform(&parse("<r/>"), &File::new("/dev/full")));
    }
}

/// Only the elements and the texts are written.
#[test]
fn given_aNodeOfAnotherType_when_writing_then_itIsSkipped() {
    let document = Document::default();
    let root = document.createElement("r");
    document.appendChild(&root);
    root.appendChild(Node::new(8, "#comment", "ignored"));
    root.appendChild(document.createTextNode("text"));

    let text = Transformer::new().toXmlText(&document);

    assert!(text.endsWith("<r>text</r>"), "{text}");
}

#[test]
fn given_aNode_when_shown_then_itsNameAndItsValue() {
    let text = Document::new().createTextNode("one");

    assert_eq!("[#text: one]", format!("{text:?}"));
}
