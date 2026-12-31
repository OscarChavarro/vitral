use vitral_base::jackson::databind::{JsonNode, ObjectMapper, ObjectWriter};
use vitral_base::java::io::{ByteArrayInputStream, IOException, InputStream};
use vitral_base::java::lang::String;
use vitral_base::java::util::Iterator;

// The expected values are those of the `ObjectMapper` and `JsonNode` of Jackson,
// except for the errors: this port gives a missing node and the problem.

fn read(text: &str) -> JsonNode {
    let mut mapper = ObjectMapper::new();
    let node = mapper.readTree(text);
    assert_eq!("", *mapper.getReadProblem(), "{text}");
    node
}

#[test]
fn valuesOfEachType() {
    // Act
    let root = read(
        " { \"text\" : \"a b\", \"yes\": true, \"no\":false, \"nothing\": null,\n\
         \t\"list\": [1, 2.5, [], {}], \"object\": {\"x\": -3} } ",
    );

    // Assert
    assert_eq!(JsonNode::OBJECT, root.r#type());
    assert_eq!(6, root.size());
    assert_eq!("a b", root.path("text").asText());
    assert_eq!(JsonNode::STRING, root.path("text").r#type());
    assert!(root.path("yes").asBoolean());
    assert!(!root.path("no").asBoolean_bool(true));
    assert!(root.path("nothing").isNull());
    let list = root.path("list");
    assert_eq!(4, list.size());
    assert!(list.path(0).isIntegralNumber());
    assert!(!list.path(1).isIntegralNumber());
    assert_eq!(2.5, list.path(1).asDouble());
    assert_eq!(0, list.path(2).size());
    assert!(list.path(3).isObject());
    assert!(list.get(4).is_none());
    assert!(list.get(-1).is_none());
    assert!(root.path("text").get(0).is_none());
    assert!(list.path(4).isMissingNode());
    assert_eq!(-3, root.path("object").path("x").asInt());
    assert!(root.path("object").path("y").path("z").isMissingNode());
}

#[test]
fn numbers() {
    // Act
    let list = read("[-12, 0, 1.25, -0.5, 1e3, 2.5E-1, 4E+2]");
    let expected = [-12.0, 0.0, 1.25, -0.5, 1000.0, 0.25, 400.0];

    // Assert
    assert_eq!(7, list.size());
    for (i, value) in (0..).zip(expected) {
        assert!(list.path(i).isNumber());
        assert_eq!(value, list.path(i).asDouble(), "{i}");
        assert_eq!(i < 2, list.path(i).isIntegralNumber(), "{i}");
    }
    assert_eq!("-12", list.path(0).asText());
    assert_eq!(1, list.path(2).asInt());
}

#[test]
fn escapesOfTexts() {
    // Act
    let text = read(r#""\"\\\/\b\f\n\r\t|\u0041|\u00e9|\u20AC|\ud83d\uDE00""#);

    // Assert
    assert_eq!("\"\\/\u{8}\u{c}\n\r\t|A|\u{e9}|\u{20ac}|\u{1f600}", text.asText());
}

#[test]
fn conversionsOfTexts() {
    // Act
    let list = read("[\" 12.5 \", \"true\", \" false \", \"other\", \"\", true, null, 0, [1]]");

    // Assert
    assert_eq!(12.5, list.path(0).asDouble());
    assert_eq!(12, list.path(0).asInt());
    assert!(list.path(1).asBoolean());
    assert!(!list.path(2).asBoolean_bool(true));
    assert!(list.path(3).asBoolean_bool(true));
    assert_eq!(7.0, list.path(3).asDouble_double(7.0));
    assert_eq!(7, list.path(4).asInt_int(7));
    assert_eq!(1.0, list.path(5).asDouble());
    assert_eq!(1, list.path(5).asInt());
    assert_eq!("true", list.path(5).asText());
    assert_eq!("null", list.path(6).asText());
    assert_eq!("none", list.path(6).asText_String("none"));
    assert!(!list.path(7).asBoolean_bool(true));
    assert_eq!("0", list.path(7).asText_String("none"));
    assert_eq!(3.0, list.path(8).asDouble_double(3.0));
    assert_eq!(3, list.path(8).asInt_int(3));
    assert_eq!("", list.path(8).asText());
    assert_eq!("none", list.path(9).asText_String("none"));
}

/// As in Jackson, the last value of a repeated name stays in the place of the first
/// one.
#[test]
fn repeatedNames() {
    // Act
    let object = read(r#"{"a": 1, "b": 2, "a": 3}"#);
    let mut names = object.fieldNames();

    // Assert
    assert_eq!(2, object.size());
    assert_eq!(3, object.path("a").asInt());
    assert_eq!("a", *names.next().unwrap());
    assert_eq!("b", *names.next().unwrap());
    assert!(!names.hasNext());
    assert!(!object.path("a").fieldNames().hasNext());
    assert_eq!(0, object.path("a").size());
}

#[test]
fn wrongTextsGiveAProblem() {
    let texts = [
        "{\"a\": 1",
        "[1, 2",
        "[1 2]",
        "{\"a\" 1}",
        "{a: 1}",
        "\"abc",
        "\"abc\\",
        "\"\\x\"",
        "\"\\u12\"",
        "\"\\u12",
        "\"\\u12G4\"",
        "\"a\nb\"",
        "1.",
        "1.x",
        "2e",
        "2e+",
        "-",
        "tru",
        "01",
        "-01",
        "[,]",
    ];
    for text in texts {
        // Arrange
        let mut mapper = ObjectMapper::new();

        // Act
        let node = mapper.readTree(text);

        // Assert
        assert!(node.isMissingNode(), "{text}");
        assert!(!mapper.getReadProblem().isEmpty(), "{text}");

        // Act: the problem is only the one of the last text
        mapper.readTree("1");

        // Assert
        assert!(mapper.getReadProblem().isEmpty(), "{text}");
    }
}

#[test]
fn nodesAreCopied() {
    // Arrange
    let mut object = JsonNode::newObject();
    let mut number = JsonNode::newIntegralNumber(4);
    object.put("value", number.clone());
    let copy = object.clone();

    // Act
    object.put("value", JsonNode::newString("changed"));
    number.put("ignored", JsonNode::newNull());

    // Assert
    assert_eq!(4, copy.path("value").asInt());
    assert_eq!("changed", object.path("value").asText());
    assert_eq!(0, number.size());
}

/// As in Jackson, whose option to fail on them is off.
#[test]
fn whatFollowsTheValueIsIgnored() {
    assert_eq!(1, read("[1] 2").size());
}

/// A stream that fails.
struct Broken;

impl InputStream for Broken {
    fn read(&mut self) -> Result<i32, IOException> {
        Err(IOException::new("lost"))
    }

    fn read_bytes(&mut self, _: &mut [u8], _: i32, _: i32) -> Result<i32, IOException> {
        self.read().map(|_| 0)
    }

    fn close(&mut self) -> Result<(), IOException> {
        Ok(())
    }
}

#[test]
fn given_aStream_when_reading_then_theTreeIsTheOneOfItsText() {
    let mut mapper = ObjectMapper::new();
    let text = format!("[{}2]", "1, ".repeat(5000));

    let node = mapper.readTree_InputStream(&mut ByteArrayInputStream::new(text.as_bytes()));

    assert_eq!(5001, node.unwrap().size());
    assert!(mapper.readTree_InputStream(&mut Broken).is_err());
}

#[test]
fn given_aTree_when_writing_then_theTextIsMinimal() {
    let text = r#"{"a":[1,-2.5,true,null,{}],"b":"\"\\\n\u0001é"}"#;

    let written = ObjectWriter::new().writeValueAsString(&read(text));

    assert_eq!(text, written);
}

#[test]
fn given_doubles_when_writing_then_theyHaveTheFewestDigits() {
    let writer = ObjectWriter::new();
    let written = |value| writer.writeValueAsString(&JsonNode::newNumber(value)).to_string();

    assert_eq!("0.1", written(0.1));
    assert_eq!("3.0", written(3.0));
    assert_eq!("1e+100", written(1e100));
    assert_eq!("0.30000000000000004", written(0.1 + 0.2));
    assert_eq!("null", written(f64::NAN));
}

#[test]
fn given_textsThatAreNotUtf8_when_writing_then_theWrongBytesAreReplaced() {
    let text = String::from(&b"a\xC3\xA9\xC3|\xED\xA0\x80|\xF0\x9F\x98\x80"[..]);

    let written = ObjectWriter::new().writeValueAsString(&JsonNode::newString(text));

    assert_eq!("\"a\u{e9}\u{fffd}|\u{fffd}\u{fffd}\u{fffd}|\u{1f600}\"", written);
}

/// A half without its pair is another character, as in Java.
#[test]
fn escapesOfHalvesOfASurrogatePair() {
    const HIGH: &[u8] = b"\xed\xa0\xbd";
    let texts = [
        (r#""\ud83dA""#, [HIGH, b"A"].concat()),
        (r#""\ud83d\u0041""#, [HIGH, b"A"].concat()),
        (r#""\ud83d\n""#, [HIGH, b"\n"].concat()),
        (r#""\ud83d\ud83d\ude00""#, [HIGH, b"\xf0\x9f\x98\x80"].concat()),
        (r#""\ude00""#, b"\xed\xb8\x80".to_vec()),
        (r#""\ud83d""#, HIGH.to_vec()),
    ];
    for (text, expected) in texts {
        assert_eq!(expected, read(text).asText().c_str(), "{text}");
    }
}

#[test]
fn aBlankContentIsMissing() {
    assert!(read(" \n").isMissingNode());
    assert_eq!("", read("").asText());
}

#[test]
fn integersOfNumbersAndTexts() {
    // The low bits of a long, and the nearest int to a double
    assert_eq!(-1294967296, read("3000000000").asInt());
    assert_eq!(1, read("9007199254740993").asInt());
    assert_eq!(i32::MAX, read("1e10").asInt());
    assert_eq!(i32::MAX, read("3000000000.5").asInt());
    assert_eq!(i32::MIN, read("-1e30").asInt());

    let asInt = |text| JsonNode::newString(text).asInt_int(42);
    assert_eq!(5, asInt("+5"));
    assert_eq!(-5, asInt(" -5 "));
    assert_eq!(7, asInt("7.9"));
    assert_eq!(1, asInt("1d"));
    assert_eq!(0, asInt("NaN"));
    assert_eq!(i32::MAX, asInt("1e10"));
    // An integer out of range is not a number
    assert_eq!(42, asInt("3000000000"));
    assert_eq!(42, asInt("-"));
    assert_eq!(42, asInt("inf"));
}

#[test]
fn doublesOfTexts() {
    let asDouble = |text| JsonNode::newString(text).asDouble_double(42.0);
    assert_eq!(f64::INFINITY, asDouble("Infinity"));
    assert_eq!(1.0, asDouble("1d"));
    assert_eq!(42.0, asDouble("inf"));
    assert_eq!(42.0, asDouble("0x10"));
}

#[test]
fn textsAndBooleansOfOtherNodes() {
    assert_eq!("1.0E10", read("1e10").asText());
    assert_eq!("-0.0", read("-0.0").asText());
    assert!(JsonNode::newNull().asBoolean_bool(true));
}

#[test]
fn given_controlCharacters_when_writing_then_theyAreEscaped() {
    let text = JsonNode::newString("\u{8}\u{c}\r\t\u{1}");

    let written = ObjectWriter::new().writeValueAsString(&text);

    assert_eq!(r#""\b\f\r\t\u0001""#, written);
}

/// Neither too long forms, nor surrogates, nor codes over U+10FFFF (RFC 3629).
#[test]
fn lengthsOfCharactersInUtf8() {
    let lengths: [(&[u8], usize); 14] = [
        (b"", 0),
        (b"a", 1),
        (b"\xc3\xa9", 2),
        (b"\xc1\x81", 0),
        (b"\xe0\xa0\x80", 3),
        (b"\xe0\x9f\x80", 0),
        (b"\xe2\x82\xac", 3),
        (b"\xf0\x90\x80\x80", 4),
        (b"\xf0\x8f\x80\x80", 0),
        (b"\xf1\x80\x80\x80", 4),
        (b"\xf4\x8f\xbf\xbf", 4),
        (b"\xf4\x90\x80\x80", 0),
        (b"\xf1\x80\x80A", 0),
        (b"\xf5\x80\x80\x80", 0),
    ];
    for (bytes, length) in lengths {
        assert_eq!(length, ObjectWriter::utf8Length(bytes), "{bytes:x?}");
    }
}
