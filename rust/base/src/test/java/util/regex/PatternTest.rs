use vitral_base::java::lang::{IllegalStateException, IndexOutOfBoundsException, ThrowableType};
use vitral_base::java::util::regex::{Matcher, Pattern};

/// The text of a group of the last match.
fn groupOf(matcher: &Matcher, group: i32) -> String {
    matcher.group_int(group).unwrap().to_string()
}

fn problemOf(regex: &str) -> String {
    Pattern::compile(regex).err().unwrap().getDescription().to_string()
}

#[test]
fn PatternFindsSuccessiveMatchesAndGroups() {
    // 1. Arrange
    let regex = format!("\"{}\"\\s*:\\s*(-?[0-9]+(?:\\.[0-9]+)?)", Pattern::quote("x.y"));
    let pattern = Pattern::compile(regex).unwrap();
    let mut matcher = pattern.matcher("{\"xzy\":9,\"x.y\" : -1.5,\"x.y\":2}");

    // Action / Assert
    assert!(matcher.find());
    assert_eq!("-1.5", groupOf(&matcher, 1));
    assert_eq!(1, matcher.groupCount());

    assert!(matcher.find());
    assert_eq!("2", groupOf(&matcher, 1));

    assert!(!matcher.find());
    let problem = matcher.group_int(1).unwrap_err();
    assert!(problem.isInstanceOf::<IllegalStateException>());
}

#[test]
fn PatternMatchesEscapedJsonStrings() {
    // 1. Arrange
    let pattern = Pattern::compile("\"name\"\\s*:\\s*\"((?:\\\\.|[^\"])*)\"").unwrap();
    let mut matcher = pattern.matcher("{\"name\":\"a \\\"quoted\\\" text\"}");
    let letters = Pattern::compile("[a-z]+").unwrap();

    // Action / Assert
    assert!(matcher.find());
    assert_eq!("a \\\"quoted\\\" text", groupOf(&matcher, 1));
    assert_eq!(1, matcher.start().unwrap());
    assert!(letters.matcher("abc").matches());
    assert!(!letters.matcher("ab1").matches());
}

/// The expected matches are those of `java.util.regex`
#[test]
fn TranslatesTheClassesOfJava() {
    let cases = [
        ("^\\S+$", "abc", true),
        ("^\\S+$", "a c", false),
        ("^\\D$", "x", true),
        ("^\\D$", "7", false),
        ("^\\W$", "-", true),
        ("^\\W$", "_", false),
        ("^a\\nb$", "a\nb", true),
        ("^a\\tb$", "a\tb", true),
        ("^a\\rb$", "a\rb", true),
        ("^[\\d_]+$", "12_3", true),
        ("^[\\d_]+$", "12a", false),
        ("^[\\s,]$", "\t", true),
        ("^[\\n\\t\\r]+$", "\r\n\t", true),
        ("^[\\n\\t\\r]+$", "n", false),
        ("^[\\.x]+$", "x.x", true),
        ("^[\\.x]+$", "\\", false),
    ];

    for (regex, text, found) in cases {
        // Action
        let mut matcher = Pattern::compile(regex).unwrap().matcher(text);

        // Assert
        assert_eq!(found, matcher.find(), "{regex} in {text}");
    }
}

#[test]
fn InvalidExpressionIsRejected() {
    // Action / Assert
    assert!(Pattern::compile("(a").is_err());
    assert!(Pattern::compile("[a").is_err());
}

#[test]
fn CopiesShareTheExpression() {
    // 1. Arrange
    let mut letters = Pattern::compile("[a-z]+").unwrap();
    let digits = Pattern::compile("[0-9]+").unwrap();
    let copy = letters.clone();

    // Action
    letters.clone_from(&digits);
    let mut first = copy.matcher("12 ab 34 cd");
    let mut second = letters.matcher("12 ab 34 cd");

    // Assert
    assert_eq!("[a-z]+", copy.pattern().to_string());
    assert_eq!("[0-9]+", letters.pattern().to_string());
    assert!(first.find());
    assert_eq!("ab", groupOf(&first, 0));
    assert_eq!(3, first.start().unwrap());
    assert_eq!(5, first.end().unwrap());
    assert!(second.find());
    assert_eq!("12", groupOf(&second, 0));

    // Action
    // The copy goes on from the position of the original
    second.clone_from(&first);

    // Assert
    assert!(second.find());
    assert_eq!("cd", groupOf(&second, 0));
    assert!(!second.find());
    assert!(!second.find());
    assert_eq!("ab", groupOf(&first, 0));
}

#[test]
fn GroupsNeedAMatch() {
    // 1. Arrange
    let mut matcher = Pattern::compile("(a)").unwrap().matcher("a");

    // Action / Assert
    assert!(matcher.group().unwrap_err().isInstanceOf::<IllegalStateException>());
    assert!(matcher.start().is_err());
    assert!(matcher.end().is_err());
    assert!(matcher.find());
    assert_eq!("a", groupOf(&matcher, 1));
    for group in [2, -1] {
        let problem = matcher.group_int(group).unwrap_err();
        assert!(problem.isInstanceOf::<IndexOutOfBoundsException>());
    }
}

/// The messages are the ones of `regcomp` of the C library of GNU.
#[test]
fn InvalidExpressionsHaveTheMessagesOfC() {
    let cases = [
        ("(a", "Unmatched ( or \\("),
        ("[a", "Unmatched [, [^, [:, [., or [="),
        ("[", "Invalid regular expression"),
        ("*a", "Invalid preceding regular expression"),
        ("a|+", "Invalid preceding regular expression"),
        ("a{2", "Unmatched \\{"),
        ("a{3,2}", "Invalid content of \\{\\}"),
        ("a{40000}", "Regular expression too big"),
        ("a\\", "Trailing backslash"),
        ("a\\1", "Invalid back reference"),
        ("[b-a]", "Invalid range end"),
        ("[[:x:]]", "Invalid character class name"),
        ("[[.ab.]]", "Invalid collation character"),
    ];
    for (regex, message) in cases {
        assert_eq!(
            format!("Invalid regular expression: {message}"),
            problemOf(regex),
            "{regex}"
        );
    }
}

/// The longest match at the leftmost place, and the groups of the C library of GNU.
#[test]
fn TheLongestMatchIsFound() {
    let cases = [
        ("a|ab", "xab", "ab", ""),
        ("(a|ab)(c|bcd)", "abcd", "abcd", "a"),
        ("(a*)(a*)", "aaa", "aaa", "aaa"),
        ("(a|b)*", "abab", "abab", "b"),
        ("(a?)*", "aa", "aa", "a"),
        ("(b?)*+", "bb", "bb", ""),
        ("(a){2,3}", "aaaa", "aaa", "a"),
        ("x(y)?", "x", "x", ""),
        ("(ab)\\1", "aababab", "abab", "ab"),
        ("\\b(\\w+)$", "one two", "two", "two"),
    ];
    for (regex, text, whole, group) in cases {
        let mut matcher = Pattern::compile(regex).unwrap().matcher(text);
        assert!(matcher.find(), "{regex}");
        assert_eq!(whole, groupOf(&matcher, 0), "{regex}");
        if matcher.groupCount() > 0 {
            assert_eq!(group, groupOf(&matcher, 1), "{regex}");
        }
    }
}

/// The C library does not end with this expression.
#[test]
fn EmptyRepetitionsOfSeveralAlternativesEnd() {
    let mut matcher = Pattern::compile("(c*()|((?:|aa)+[\\w-]+[\\w-])a|b*)+")
        .unwrap()
        .matcher("aaa_1");
    assert!(matcher.find());
    assert_eq!("aaa", groupOf(&matcher, 0));
}

#[test]
fn EmptyMatchesAdvance() {
    let mut matcher = Pattern::compile("a*").unwrap().matcher("baac");
    let mut places = Vec::new();
    while matcher.find() {
        places.push((matcher.start().unwrap(), matcher.end().unwrap()));
    }
    assert_eq!(vec![(0, 0), (1, 3), (3, 3), (4, 4)], places);
}
