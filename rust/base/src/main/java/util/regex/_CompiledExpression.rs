use crate::java::lang::{String, StringBuilder};
use crate::java::util::ArrayList;
use crate::java::util::regex::{_PosixExpression, PatternSyntaxException};

/// Compiled POSIX expression shared by a `Pattern` and its matchers, with the
/// POSIX group that corresponds to each Java capturing group.
///
/// Rust port note: `Arc` counts its references.
pub struct _CompiledExpression {
    expression: _PosixExpression,
    /// Index 0 is the whole match, then one entry per Java group
    posixGroupOfJavaGroup: ArrayList<i32>,
}

/// Appends the POSIX bracket expression contents for a Java class escape
/// (`\s`, `\d`, `\w`), or returns false if `escape` is not one of them.
fn appendClassContents(escape: u8, out: &mut StringBuilder) -> bool {
    let contents = match escape {
        b's' => "[:space:]",
        b'd' => "0-9",
        b'w' => "[:alnum:]_",
        _ => return false,
    };
    out.append(contents);
    true
}

/// The character of the escapes `\n`, `\t` and `\r`.
fn controlCharacter(escape: u8) -> Option<u8> {
    match escape {
        b'n' => Some(b'\n'),
        b't' => Some(b'\t'),
        b'r' => Some(b'\r'),
        _ => None,
    }
}

/// Translates a Java expression to POSIX extended syntax. `posixGroupOfJavaGroup`
/// receives the POSIX group of each Java capturing group (index 0 is the whole
/// match).
fn translate(javaRegex: &String, out: &mut StringBuilder, posixGroupOfJavaGroup: &mut ArrayList<i32>) {
    let mut posixGroups = 0;
    posixGroupOfJavaGroup.clear();
    posixGroupOfJavaGroup.add(0);

    let mut i = 0;
    while i < javaRegex.length() {
        let c = javaRegex.charAt(i);
        if c == b'\\' && i + 1 < javaRegex.length() {
            i += 1;
            translateEscape(javaRegex.charAt(i), out);
        } else if c == b'[' {
            i = translateBracket(javaRegex, i + 1, out);
            if i >= javaRegex.length() {
                // Without its end: `_PosixExpression` rejects it, as Java does
                break;
            }
            out.append(b']');
        } else if c == b'(' {
            posixGroups += 1;
            if javaRegex.startsWith_int("?:", i + 1) {
                i += 2;
            } else {
                posixGroupOfJavaGroup.add(posixGroups);
            }
            out.append(b'(');
        } else {
            out.append(c);
        }
        i += 1;
    }
}

/// The character after a backslash, out of a bracket expression.
fn translateEscape(next: u8, out: &mut StringBuilder) {
    let mut contents = StringBuilder::new();
    if appendClassContents(next, &mut contents) {
        out.append("[").append(contents.toString()).append("]");
    } else if matches!(next, b'S' | b'D' | b'W') {
        appendClassContents(next.to_ascii_lowercase(), &mut contents);
        out.append("[^").append(contents.toString()).append("]");
    } else if let Some(control) = controlCharacter(next) {
        out.append(control);
    } else {
        out.append(b'\\').append(next);
    }
}

/// The bracket expression whose contents start at `begin`, without its end. Gives
/// the index of its end. POSIX takes backslashes literally.
fn translateBracket(javaRegex: &String, begin: i32, out: &mut StringBuilder) -> i32 {
    let mut i = begin;
    out.append(b'[');
    if javaRegex.charAt(i) == b'^' {
        out.append(b'^');
        i += 1;
    }
    let mut first = true;
    while i < javaRegex.length() && (first || javaRegex.charAt(i) != b']') {
        first = false;
        let member = javaRegex.charAt(i);
        if member == b'\\' && i + 1 < javaRegex.length() {
            i += 1;
            let next = javaRegex.charAt(i);
            if !appendClassContents(next, out) {
                out.append(controlCharacter(next).unwrap_or(next));
            }
        } else {
            out.append(member);
        }
        i += 1;
    }
    i
}

impl _CompiledExpression {
    /// `javaRegex`: expression in Java syntax.
    pub fn new(javaRegex: &String) -> Result<_CompiledExpression, PatternSyntaxException> {
        let mut posixRegex = StringBuilder::new();
        let mut posixGroupOfJavaGroup = ArrayList::new();
        translate(javaRegex, &mut posixRegex, &mut posixGroupOfJavaGroup);
        match _PosixExpression::compile(posixRegex.toString().c_str()) {
            Ok(expression) => Ok(_CompiledExpression {
                expression,
                posixGroupOfJavaGroup,
            }),
            Err(message) => Err(PatternSyntaxException::new_String_int(
                String::from("Invalid regular expression: ") + message,
                javaRegex,
                -1,
            )),
        }
    }

    pub fn getExpression(&self) -> &_PosixExpression {
        &self.expression
    }

    pub fn getPosixGroupOfJavaGroup(&self) -> &ArrayList<i32> {
        &self.posixGroupOfJavaGroup
    }
}
