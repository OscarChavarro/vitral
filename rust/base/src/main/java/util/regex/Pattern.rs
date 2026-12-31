use std::sync::Arc;

use crate::java::lang::{String, StringBuilder};
use crate::java::util::regex::{_CompiledExpression, Matcher, PatternSyntaxException};

/// Emulation of `java.util.regex.Pattern` over POSIX extended regular
/// expressions. The Java expression is translated to the POSIX syntax:
/// character classes, groups, non capturing groups `(?:...)`, alternatives,
/// quantifiers, back references, `\s`, `\S`, `\d`, `\D`, `\w`, `\W`, `\b`, `\B`,
/// `\A`, `\z` and the escapes of characters are supported. Java only features (lazy
/// and possessive quantifiers, lookaround, classes inside other ones, `\Q...\E`
/// inside patterns) are not: `quote` escapes each special character instead, and the
/// other escapes with a letter are a `PatternSyntaxException`. A character is a byte,
/// and `$` only matches at the end of the text, not before its last end of line. As
/// POSIX matching finds the longest match at the leftmost position, alternatives that
/// are prefixes of other alternatives may select a longer text than Java.
#[derive(Clone)]
pub struct Pattern {
    patternText: String,
    expressionRef: Arc<_CompiledExpression>,
}

impl Pattern {
    /// An error when the expression is not valid.
    pub fn compile(regex: impl AsRef<[u8]>) -> Result<Pattern, PatternSyntaxException> {
        let patternText = String::from(regex.as_ref());
        let expressionRef = Arc::new(_CompiledExpression::new(&patternText)?);
        Ok(Pattern {
            patternText,
            expressionRef,
        })
    }

    /// An expression matching the given text literally.
    pub fn quote(text: impl AsRef<[u8]>) -> String {
        let special = b"\\^$.|?*+()[]{}";
        let mut quoted = StringBuilder::new();
        for &symbol in String::from(text.as_ref()).c_str() {
            if special.contains(&symbol) {
                quoted.append(b'\\');
            }
            quoted.append(symbol);
        }
        quoted.toString()
    }

    /// `input`: text to search; the matcher keeps its own copy.
    pub fn matcher(&self, input: impl AsRef<[u8]>) -> Matcher {
        Matcher::_new(Arc::clone(&self.expressionRef), String::from(input.as_ref()))
    }

    pub fn pattern(&self) -> &String {
        &self.patternText
    }
}
