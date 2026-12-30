use std::sync::Arc;

use crate::java::lang::{IllegalStateException, IndexOutOfBoundsException, RuntimeException, String};
use crate::java::util::regex::{_CompiledExpression, _PosixMatch};

/// Emulation of `java.util.regex.Matcher`: finds the successive matches of a
/// `Pattern` over a text.
#[derive(Clone)]
pub struct Matcher {
    expressionRef: Arc<_CompiledExpression>,
    input: String,
    groups: Vec<_PosixMatch>,
    searchFrom: i32,
    matched: bool,
}

impl Matcher {
    /// Internal to `Pattern.matcher`: a matcher of the text.
    pub fn _new(expressionRef: Arc<_CompiledExpression>, input: String) -> Matcher {
        let groups = vec![_PosixMatch::NONE; expressionRef.getExpression().getNumberOfGroups() + 1];
        Matcher {
            expressionRef,
            input,
            groups,
            searchFrom: 0,
            matched: false,
        }
    }

    /// Finds the next match, after the previous one. True if one was found.
    pub fn find(&mut self) -> bool {
        if self.searchFrom > self.input.length() {
            self.matched = false;
            return false;
        }
        let from = self.searchFrom;
        let text = &self.input.c_str()[from as usize..];
        self.matched = self
            .expressionRef
            .getExpression()
            .execute(text, from == 0, &mut self.groups);
        if !self.matched {
            self.searchFrom = self.input.length() + 1;
            return false;
        }
        // Offsets are relative to the start of the search
        for group in &mut self.groups {
            if group.begin >= 0 {
                group.begin += from;
                group.end += from;
            }
        }
        let _PosixMatch { begin, end } = self.groups[0];
        // An empty match advances one character, as Java does
        self.searchFrom = if end > begin { end } else { end + 1 };
        true
    }

    /// True if the whole text matches.
    pub fn matches(&mut self) -> bool {
        self.searchFrom = self.input.length() + 1;
        self.matched = self
            .expressionRef
            .getExpression()
            .execute(self.input.c_str(), true, &mut self.groups)
            && self.groups[0].begin == 0
            && self.groups[0].end == self.input.length();
        self.matched
    }

    fn lastMatch(&self) -> Result<_PosixMatch, IllegalStateException> {
        if self.matched {
            Ok(self.groups[0])
        } else {
            Err(IllegalStateException::new("No match found"))
        }
    }

    /// The text of a group (0 for the whole match) in the last match, empty if it
    /// did not take part in it (Java returns null). The error is
    /// `IllegalStateException` if there is no match, or
    /// `IndexOutOfBoundsException` if there is no such group.
    pub fn group_int(&self, group: i32) -> Result<String, RuntimeException> {
        self.lastMatch()?;
        if group < 0 || group > self.groupCount() {
            return Err(IndexOutOfBoundsException::new(format!("No group {group}")).into());
        }
        let posixGroup = self.expressionRef.getPosixGroupOfJavaGroup()[i64::from(group)];
        let part = self.groups[posixGroup as usize];
        if part.begin < 0 {
            return Ok(String::new());
        }
        Ok(self.input.substring_int(part.begin, part.end))
    }

    /// The text of the last match.
    pub fn group(&self) -> Result<String, RuntimeException> {
        self.group_int(0)
    }

    /// The number of capturing groups of the pattern.
    pub fn groupCount(&self) -> i32 {
        self.expressionRef.getPosixGroupOfJavaGroup().size() as i32 - 1
    }

    /// The index of the start of the last match.
    pub fn start(&self) -> Result<i32, IllegalStateException> {
        Ok(self.lastMatch()?.begin)
    }

    /// The index after the end of the last match.
    pub fn end(&self) -> Result<i32, IllegalStateException> {
        Ok(self.lastMatch()?.end)
    }
}
