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

/// Appends the members of the POSIX bracket expression of a Java class escape
/// (`\s`, `\d`, `\w` and their opposites), or returns false if `escape` is not one of
/// them.
fn appendClassContents(escape: u8, out: &mut StringBuilder) -> bool {
    let contents: &[u8] = match escape {
        b's' => b"[:space:]",
        b'S' => b"\x01-\x08\x0E-\x1F!-\xFF",
        b'd' => b"0-9",
        b'D' => b"\x01-/:-\xFF",
        b'w' => b"[:alnum:]_",
        b'W' => b"\x01-/:-@[-^`{-\xFF",
        _ => return false,
    };
    out.append(String::from(contents));
    true
}

/// The character of a Java escape (`\n`, `\t`, ...).
fn controlCharacter(escape: u8) -> Option<u8> {
    match escape {
        b'n' => Some(b'\n'),
        b't' => Some(b'\t'),
        b'r' => Some(b'\r'),
        b'f' => Some(0x0C),
        b'a' => Some(0x07),
        b'e' => Some(0x1B),
        _ => None,
    }
}

/// An escape without a meaning is an error in Java, or something that this layer does
/// not have.
fn checkLiteralEscape(escape: u8, javaRegex: &String, index: i32) -> Result<(), PatternSyntaxException> {
    if escape.is_ascii_alphabetic() || escape == b'0' {
        return Err(PatternSyntaxException::new_String_int(
            "Illegal/unsupported escape sequence",
            javaRegex,
            index,
        ));
    }
    Ok(())
}

/// Appends the POSIX form of a Java escape out of a bracket expression. `index`: place
/// of the character after the backslash.
fn translateEscape(
    javaRegex: &String,
    index: i32,
    posixGroupOfJavaGroup: &ArrayList<i32>,
    out: &mut StringBuilder,
) -> Result<(), PatternSyntaxException> {
    let escape = javaRegex.charAt(index);
    let mut contents = StringBuilder::new();
    if appendClassContents(escape, &mut contents) {
        out.append("[").append(contents.toString()).append("]");
        return Ok(());
    }
    if let Some(control) = controlCharacter(escape) {
        out.append(control);
        return Ok(());
    }
    match escape {
        b'b' | b'B' => out.append(b'\\').append(escape),
        b'A' => out.append("\\`"),
        b'z' => out.append("\\'"),
        // Without a backslash, that makes an anchor of them in POSIX
        b'<' | b'>' | b'`' | b'\'' => out.append(escape),
        b'1'..=b'9' if i64::from(escape - b'0') < posixGroupOfJavaGroup.size() => out
            .append(b'\\')
            .append(posixGroupOfJavaGroup[i64::from(escape - b'0')]),
        _ => {
            checkLiteralEscape(escape, javaRegex, index)?;
            out.append(b'\\').append(escape)
        }
    };
    Ok(())
}

/// Appends the POSIX form of a Java escape inside a bracket expression, where POSIX
/// takes backslashes literally. `index`: place of the character after the backslash.
fn translateBracketEscape(
    javaRegex: &String,
    index: i32,
    out: &mut StringBuilder,
) -> Result<(), PatternSyntaxException> {
    let escape = javaRegex.charAt(index);
    if appendClassContents(escape, out) {
        return Ok(());
    }
    if let Some(control) = controlCharacter(escape) {
        out.append(control);
        return Ok(());
    }
    checkLiteralEscape(escape, javaRegex, index)?;
    if matches!(escape, b']' | b'[' | b'^' | b'-') {
        // As a collating symbol it has no special meaning
        out.append("[.").append(escape).append(".]");
    } else {
        out.append(escape);
    }
    Ok(())
}

/// Translates a Java expression to POSIX extended syntax. `posixGroupOfJavaGroup`
/// receives the POSIX group of each Java capturing group (index 0 is the whole
/// match).
fn translate(
    javaRegex: &String,
    out: &mut StringBuilder,
    posixGroupOfJavaGroup: &mut ArrayList<i32>,
) -> Result<(), PatternSyntaxException> {
    let mut posixGroups = 0;
    let mut openGroups = 0;
    posixGroupOfJavaGroup.clear();
    posixGroupOfJavaGroup.add(0);

    let mut i = 0;
    while i < javaRegex.length() {
        let c = javaRegex.charAt(i);
        if c == b'\\' && i + 1 < javaRegex.length() {
            i += 1;
            translateEscape(javaRegex, i, posixGroupOfJavaGroup, out)?;
        } else if c == b'[' {
            i = translateBracket(javaRegex, i + 1, out)?;
            if i >= javaRegex.length() {
                // Without its end: `_PosixExpression` rejects it, as Java does
                break;
            }
            out.append(b']');
        } else if c == b'(' {
            posixGroups += 1;
            openGroups += 1;
            if javaRegex.startsWith_int("?:", i + 1) {
                i += 2;
            } else {
                posixGroupOfJavaGroup.add(posixGroups);
            }
            out.append(b'(');
        } else if c == b')' {
            if openGroups == 0 {
                // A normal character in POSIX
                return Err(PatternSyntaxException::new_String_int(
                    "Unmatched closing ')'",
                    javaRegex,
                    i - 1,
                ));
            }
            openGroups -= 1;
            out.append(b')');
        } else if c == b'.' {
            // Not the ends of line, as in Java
            out.append("[^\n\r]");
        } else {
            out.append(c);
        }
        i += 1;
    }
    Ok(())
}

/// Appends the bracket expression whose contents start at `begin`, without its end.
/// Gives the index of its end.
fn translateBracket(javaRegex: &String, begin: i32, out: &mut StringBuilder) -> Result<i32, PatternSyntaxException> {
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
            translateBracketEscape(javaRegex, i, out)?;
        } else {
            out.append(member);
        }
        i += 1;
    }
    Ok(i)
}

impl _CompiledExpression {
    /// `javaRegex`: expression in Java syntax.
    pub fn new(javaRegex: &String) -> Result<_CompiledExpression, PatternSyntaxException> {
        let mut posixRegex = StringBuilder::new();
        let mut posixGroupOfJavaGroup = ArrayList::new();
        translate(javaRegex, &mut posixRegex, &mut posixGroupOfJavaGroup)?;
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
