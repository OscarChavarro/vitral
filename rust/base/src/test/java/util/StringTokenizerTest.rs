use vitral_base::java::lang::ThrowableType;
use vitral_base::java::util::{NoSuchElementException, StringTokenizer};

fn tokensOf(mut tokenizer: StringTokenizer) -> Vec<String> {
    let mut tokens = Vec::new();
    while tokenizer.hasMoreTokens() {
        tokens.push(tokenizer.nextToken().unwrap().to_string());
    }
    assert!(tokenizer.nextToken().is_err());
    tokens
}

#[test]
fn given_whiteSpace_when_tokenizing_then_theWords() {
    assert_eq!(vec!["a", "bc", "d"], tokensOf(StringTokenizer::new(" a\tbc\n\r\x0Cd ")));
    assert!(tokensOf(StringTokenizer::new("")).is_empty());
    assert!(tokensOf(StringTokenizer::new(" \t ")).is_empty());
}

#[test]
fn given_delimiters_when_tokenizing_then_thePartsThatAreNotEmpty() {
    assert_eq!(
        vec!["x", "y z", "w"],
        tokensOf(StringTokenizer::new_String(",x,;y z;;w", ",;"))
    );
    assert_eq!(vec!["a b"], tokensOf(StringTokenizer::new_String("a b", "")));
}

#[test]
fn TokenizerWithoutTokens() {
    assert_eq!(vec!["a", "b"], tokensOf(StringTokenizer::new_String(" a,b ", " ,")));
    let problem = StringTokenizer::new_String(" ,", " ,").nextToken().unwrap_err();
    assert!(problem.isInstanceOf::<NoSuchElementException>());
}
