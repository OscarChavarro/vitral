use vitral_base::java::io::{ByteArrayInputStream, InputStreamReader, StreamTokenizer};

// The expected tokens are those of `java.io.StreamTokenizer`.

type Tokenizer<'a> = StreamTokenizer<InputStreamReader<ByteArrayInputStream<&'a str>>>;

fn newTokenizer(text: &str) -> Tokenizer<'_> {
    StreamTokenizer::new(InputStreamReader::new(ByteArrayInputStream::new(text)))
}

/// All the tokens: words, numbers between <> and characters between ''.
fn all(tokenizer: &mut Tokenizer) -> String {
    let mut result = String::new();
    while tokenizer.nextToken().unwrap() != StreamTokenizer::TT_EOF {
        result += &match tokenizer.ttype {
            StreamTokenizer::TT_WORD => tokenizer.sval._asStr().into_owned(),
            StreamTokenizer::TT_NUMBER => format!("<{:.6}>", tokenizer.nval),
            StreamTokenizer::TT_EOL => "EOL".to_string(),
            character => format!("'{}'", char::from(character as u8)),
        };
        result += " ";
    }
    result
}

#[test]
fn numbers() {
    assert_eq!(
        "<12.000000> <-3.000000> <0.250000> <-0.500000> ",
        all(&mut newTokenizer("12 -3 0.25 -.5"))
    );
    assert_eq!(
        "<1.125000> a <7.000000> '-' b '-' <-2.000000> ",
        all(&mut newTokenizer("1.125a 7 -b --2"))
    );
    assert_eq!("<1.200000> <0.300000> ", all(&mut newTokenizer("1.2.3")));
}

/// Each one of the three kinds of line terminator is one token.
#[test]
fn endsOfLine() {
    // Arrange
    let mut significant = newTokenizer("a\nb\r\nc\rd\r");
    let mut ignored = newTokenizer("a\nb\r\nc\rd\r");
    significant.eolIsSignificant(true);

    // Act
    let withLines = all(&mut significant);
    let withoutLines = all(&mut ignored);

    // Assert
    assert_eq!("a EOL b EOL c EOL d EOL ", withLines);
    assert_eq!("a b c d ", withoutLines);
}

#[test]
fn longWord() {
    let word = "w".repeat(5000);

    assert_eq!(word.clone() + " end ", all(&mut newTokenizer(&(word + " end"))));
}

#[test]
fn comments() {
    // Arrange
    let mut shell = newTokenizer("a # b c\nd # e");
    shell.commentChar(i32::from(b'#'));

    // Act / Assert
    assert_eq!("a d ", all(&mut shell));
}

/// The end of the stream is found after a "-", and again after it.
#[test]
fn endAfterAMinus() {
    let mut tokenizer = newTokenizer("-");
    tokenizer.slashSlashComments(true);
    tokenizer.slashStarComments(true);

    assert_eq!(i32::from(b'-'), tokenizer.nextToken().unwrap());
    assert_eq!(StreamTokenizer::TT_EOF, tokenizer.nextToken().unwrap());
    assert_eq!(StreamTokenizer::TT_EOF, tokenizer.nextToken().unwrap());
}

/// The end comes just after a character that was read in advance.
#[test]
fn given_aSignAtTheEnd_when_askingForMore_then_itIsTheEnd() {
    let mut tokenizer = newTokenizer("-");

    assert_eq!(i32::from(b'-'), tokenizer.nextToken().unwrap());
    assert_eq!(StreamTokenizer::TT_EOF, tokenizer.nextToken().unwrap());
    assert_eq!(StreamTokenizer::TT_EOF, tokenizer.nextToken().unwrap());
}

/// A character that is neither of a word nor of a number is its own type.
#[test]
fn ordinaryCharacters() {
    assert_eq!(
        "a '+' b '(' <1.000000> ')' '$' <-0.000000> ",
        all(&mut newTokenizer("a+b (1) $ -."))
    );
}

#[test]
fn withoutSyntaxEveryCharacterIsOrdinary() {
    // Arrange
    let mut tokenizer = newTokenizer("a1 \n");
    tokenizer.resetSyntax();

    // Act / Assert
    assert_eq!("'a' '1' ' ' EOL ", all(&mut tokenizer));
}

#[test]
fn endAfterACarriageReturn() {
    // Arrange
    let mut tokenizer = newTokenizer("a\r\n");
    tokenizer.eolIsSignificant(true);

    // Act / Assert
    assert_eq!("a EOL ", all(&mut tokenizer));
}
