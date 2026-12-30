use crate::java::lang::{Exception, IllegalArgumentException, RuntimeException, String, Throwable, ThrowableType};
use crate::throwable;

throwable!(
    /// Emulation of `java.util.regex.PatternSyntaxException`: a wrong regular
    /// expression. It is made with `new_String_int`.
    PatternSyntaxException, "java.util.regex.PatternSyntaxException",
    IllegalArgumentException, RuntimeException, Exception, Throwable
);

struct Detail {
    description: String,
    pattern: String,
    index: i32,
}

static NO_TEXT: String = String::new();

impl PatternSyntaxException {
    /// `description`: description of the error. `regex`: the expression. `index`:
    /// place of the error in the expression, or -1 when it is not known.
    pub fn new_String_int(
        description: impl AsRef<[u8]>,
        regex: impl AsRef<[u8]>,
        index: i32,
    ) -> PatternSyntaxException {
        let description = String::from(description.as_ref());
        let pattern = String::from(regex.as_ref());
        let mut exception = PatternSyntaxException::new(makeMessage(&description, &pattern, index));
        exception.0._setDetail(Detail {
            description,
            pattern,
            index,
        });
        exception
    }

    fn detail(&self) -> Option<&Detail> {
        self._asThrowable()._getDetail::<Detail>()
    }

    pub fn getIndex(&self) -> i32 {
        self.detail().map_or(-1, |detail| detail.index)
    }

    pub fn getDescription(&self) -> &String {
        self.detail().map_or(&NO_TEXT, |detail| &detail.description)
    }

    pub fn getPattern(&self) -> &String {
        self.detail().map_or(&NO_TEXT, |detail| &detail.pattern)
    }
}

fn makeMessage(description: &String, regex: &String, index: i32) -> String {
    let mut message = description.clone();
    if index >= 0 {
        message += " near index ";
        message += String::valueOf(index);
    }
    message += "\n";
    message += regex;
    if index >= 0 && index < regex.length() {
        message += "\n";
        for i in 0..index {
            message += if regex.charAt(i) == b'\t' { "\t" } else { " " };
        }
        message += "^";
    }
    message
}
