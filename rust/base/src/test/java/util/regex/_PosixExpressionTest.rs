use vitral_base::java::util::regex::{_PosixExpression, _PosixMatch};

// The expected values are the ones of `regcomp` and `regexec` of the C library of GNU
// in the locale `C`

/// The places of the match and of its first group, or an empty list without a match.
fn placesOf(regex: &str, text: &str) -> Vec<(i32, i32)> {
    let expression = _PosixExpression::compile(regex.as_bytes()).unwrap();
    let mut groups = vec![_PosixMatch::NONE; expression.getNumberOfGroups() + 1];
    if !expression.execute(text.as_bytes(), 0, &mut groups) {
        return Vec::new();
    }
    groups.iter().take(2).map(|place| (place.begin, place.end)).collect()
}

fn problemOf(regex: &str) -> &'static str {
    _PosixExpression::compile(regex.as_bytes()).err().unwrap()
}

#[test]
fn given_anchors_when_executing_then_theirPlaces() {
    let cases: [(&str, &str, &[(i32, i32)]); 11] = [
        ("\\<b", "ab b", &[(3, 4)]),
        ("a\\>", "ab ba", &[(4, 5)]),
        ("\\Ba", "a ba", &[(3, 4)]),
        ("\\B", "  ", &[(0, 0)]),
        ("\\B", "ab", &[(1, 1)]),
        ("\\bb", "ab b", &[(3, 4)]),
        ("a\\'", "aba", &[(2, 3)]),
        ("\\`a", "ba", &[]),
        ("\\`a", "ab", &[(0, 1)]),
        ("\\W+", "ab, c", &[(2, 4)]),
        ("\\s\\S", "a\t b", &[(2, 4)]),
    ];
    for (regex, text, places) in cases {
        assert_eq!(places, placesOf(regex, text), "{regex} in {text}");
    }
}

#[test]
fn given_aSearchThatDoesNotStartAtTheFirstCharacter_when_executing_then_theAnchorsSeeTheOnesBefore() {
    let cases = [
        ("^a", None),
        ("\\`a", None),
        ("\\<a", Some(3)),
        ("\\Ba", Some(1)),
        ("a", Some(1)),
    ];
    for (regex, begin) in cases {
        let mut groups = [_PosixMatch::NONE];
        let expression = _PosixExpression::compile(regex.as_bytes()).unwrap();
        assert_eq!(begin.is_some(), expression.execute(b"aa a", 1, &mut groups), "{regex}");
        assert_eq!(begin.unwrap_or(-1), groups[0].begin, "{regex}");
    }
}

#[test]
fn given_repetitions_when_executing_then_theirPlaces() {
    let cases: [(&str, &str, &[(i32, i32)]); 14] = [
        ("a{,2}b", "aaab", &[(1, 4)]),
        ("a{,}", "aaa", &[(0, 3)]),
        ("xa{0}b", "axb", &[(1, 3)]),
        ("a{2}", "aaa", &[(0, 2)]),
        ("a{2,}", "baaaa", &[(1, 5)]),
        ("a**", "aab", &[(0, 2)]),
        ("(ab){1,3}", "abababab", &[(0, 6), (4, 6)]),
        ("(a|b){2,4}", "ababab", &[(0, 4), (3, 4)]),
        ("()a", "a", &[(0, 1), (0, 0)]),
        ("(|a)b", "ab", &[(0, 2), (0, 1)]),
        ("a||b", "b", &[(0, 1)]),
        // Nothing can be repeated
        ("ba{0}*c", "abc", &[(1, 3)]),
        // Out of a group or of an interval they are normal characters
        ("a)b}", "a)b}", &[(0, 4)]),
        ("(a)}", "a}", &[(0, 2), (0, 1)]),
    ];
    for (regex, text, places) in cases {
        assert_eq!(places, placesOf(regex, text), "{regex} in {text}");
    }
}

#[test]
fn given_setsOutOfTheBrackets_when_executing_then_theirPlaces() {
    let cases: [(&str, &str, &[(i32, i32)]); 3] = [
        ("a.c", "a\nc", &[(0, 3)]),
        ("a.", "a", &[]),
        ("\\w+", "- a_1", &[(2, 5)]),
    ];
    for (regex, text, places) in cases {
        assert_eq!(places, placesOf(regex, text), "{regex} in {text}");
    }
}

#[test]
fn given_bracketExpressions_when_executing_then_theirCharacters() {
    let cases: [(&str, &str, &[(i32, i32)]); 11] = [
        ("[]a]+", "x]a]", &[(1, 4)]),
        ("[^]a]+", "x]a]", &[(0, 1)]),
        ("[--a]+", "x@-", &[(1, 3)]),
        ("[a-]+", "x-a", &[(1, 3)]),
        ("[-a]+", "x-a", &[(1, 3)]),
        ("[%--]+", "&-.", &[(0, 2)]),
        ("[a%-+]", "-", &[]),
        ("[[:alpha:]-]+", "1a-", &[(1, 3)]),
        ("[[.a.]-c]+", "xabc", &[(1, 4)]),
        ("[a-[.c.]]+", "xabcd", &[(1, 4)]),
        ("[[=a=]b]+", "xab", &[(1, 3)]),
    ];
    for (regex, text, places) in cases {
        assert_eq!(places, placesOf(regex, text), "{regex} in {text}");
    }
}

#[test]
fn given_characterClasses_when_executing_then_theCharactersOfTheLocaleC() {
    // How many characters each class has, and the sum of them
    let cases = [
        ("alnum", 62, 5387),
        ("alpha", 52, 4862),
        ("blank", 2, 41),
        ("cntrl", 32, 623),
        ("digit", 10, 525),
        ("graph", 94, 7473),
        ("lower", 26, 2847),
        ("print", 95, 7505),
        ("punct", 32, 2086),
        ("space", 6, 87),
        ("upper", 26, 2015),
        ("xdigit", 22, 1527),
    ];
    for (name, count, sum) in cases {
        let expression = _PosixExpression::compile(format!("^[[:{name}:]]$").as_bytes()).unwrap();
        let members: Vec<i32> = (1..=255u8)
            .filter(|&c| expression.execute(&[c], 0, &mut [_PosixMatch::NONE]))
            .map(i32::from)
            .collect();
        assert_eq!((count, sum), (members.len(), members.iter().sum()), "{name}");
    }
}

#[test]
fn given_backReferences_when_executing_then_theirPlaces() {
    let cases: [(&str, &str, &[(i32, i32)]); 8] = [
        ("(a|b)c\\1|^d", "bca d", &[]),
        ("(a|b)c\\1|^d", "bca bcb", &[(4, 7), (4, 5)]),
        ("(a*)(a|aa)*\\1$", "aaaaa", &[(0, 5), (0, 2)]),
        ("(a|a)*\\1$", "aaaa", &[(0, 4), (2, 3)]),
        // A group without a match has no text to repeat
        ("(x)?\\1y", "y", &[]),
        ("(x)?\\1y", "xxy", &[(0, 3), (0, 1)]),
        ("(a){0}\\1", "a", &[]),
        ("(a)\\1|^b$", "cb", &[]),
    ];
    for (regex, text, places) in cases {
        assert_eq!(places, placesOf(regex, text), "{regex} in {text}");
    }
}

#[test]
fn given_wrongExpressions_when_compiling_then_theMessagesOfC() {
    let longName = format!("[[:{}:]]", "a".repeat(40));
    let cases = [
        (
            "Invalid content of \\{\\}",
            &["a{x}", "a{1x}", "a{1,x}", "a{;}", "a{}"] as &[&str],
        ),
        (
            "Invalid preceding regular expression",
            &["{", "?", "a|*b", "(*a)", "^*", "(?:a)"],
        ),
        ("Invalid regular expression", &["[", "[^"]),
        (
            "Unmatched [, [^, [:, [., or [=",
            &[
                "[a",
                "[^]",
                "[a-",
                "[a-c",
                "[[:alpha:",
                "[[:alpha:]",
                "[[:alpha",
                "[[.a",
                &longName,
            ],
        ),
        (
            "Invalid range end",
            &[
                "[a--]",
                "[a-c-e]",
                "[c-a]",
                "[[:alpha:]-z]",
                "[a-[=c=]]",
                "[a-[:alpha:]]",
                "[[=a=]-c]",
            ],
        ),
        (
            "Invalid collation character",
            &["[[=ab=]]", "[[.ab.]-c]", "[a-[.bc.]]", "[[..]]"],
        ),
        ("Invalid back reference", &["(a)|b\\1", "\\1(a)", "(a\\1)"]),
    ];
    for (message, expressions) in cases {
        for expression in expressions {
            assert_eq!(message, problemOf(expression), "{expression}");
        }
    }
}

/// The limits of this implementation: an error, and not the end of the memory or of the
/// stack.
#[test]
fn given_tooLargeExpressions_when_compiling_then_memoryExhausted() {
    let nested = |depth: usize| "(".repeat(depth) + "a" + &")".repeat(depth);
    assert_eq!(vec![(0, 1), (0, 1)], placesOf(&nested(999), "a"));
    assert_eq!("Memory exhausted", problemOf(&nested(1002)));
    assert_eq!("Memory exhausted", problemOf("(((a{200}){200}){200}){200}"));
}
