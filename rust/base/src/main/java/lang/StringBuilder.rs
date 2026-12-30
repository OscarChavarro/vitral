use crate::java::lang::{
    Appendable, CharSequence, Double, Exception, IndexOutOfBoundsException, String, StringIndexOutOfBoundsException,
};

/// Emulation of `java.lang.StringBuilder`.
///
/// The null characters added by `setLength` are part of the text, but `toString`
/// ends at the first one, as `String` does.
#[derive(Clone, Default)]
pub struct StringBuilder {
    value: Vec<u8>,
}

impl StringBuilder {
    pub fn new() -> StringBuilder {
        StringBuilder {
            value: Vec::with_capacity(16),
        }
    }

    pub fn new_String(text: impl AsRef<[u8]>) -> StringBuilder {
        let mut builder = StringBuilder::new();
        builder.append(text.as_ref());
        builder
    }

    pub fn length(&self) -> i32 {
        self.value.len() as i32
    }

    /// The null character when the index is not in the text.
    pub fn charAt(&self, index: i32) -> u8 {
        if index < 0 || index >= self.length() {
            return b'\0';
        }
        self.value[index as usize]
    }

    pub fn subSequence(&self, start: i32, end: i32) -> Result<String, StringIndexOutOfBoundsException> {
        if start < 0 || start > end || end > self.length() {
            return Err(StringIndexOutOfBoundsException::new(format!(
                "start {start}, end {end}, length {}",
                self.length()
            )));
        }
        Ok(String::from(&self.value[start as usize..end as usize]))
    }

    /// Cuts the text, or adds null characters to it.
    pub fn setLength(&mut self, newLength: i32) -> Result<(), IndexOutOfBoundsException> {
        if newLength < 0 {
            return Err(IndexOutOfBoundsException::new(
                "StringBuilder::setLength: negative length",
            ));
        }
        self.value.resize(newLength as usize, 0);
        Ok(())
    }

    /// Appends a text, a character, a number (a `double` as Java writes it) or a
    /// `boolean`.
    pub fn append(&mut self, value: impl _Appended) -> &mut StringBuilder {
        value._appendTo(&mut self.value);
        self
    }

    /// Appends `length` characters of `text`, from `offset`.
    pub fn _append_int_int(&mut self, text: impl AsRef<[u8]>, offset: i32, length: i32) -> &mut StringBuilder {
        if length > 0 {
            self.value
                .extend_from_slice(&text.as_ref()[offset as usize..(offset + length) as usize]);
        }
        self
    }

    /// Appends the characters of `text` from `start` to `end` (not included).
    pub fn append_int_int(
        &mut self,
        text: &String,
        start: i32,
        end: i32,
    ) -> Result<&mut StringBuilder, IndexOutOfBoundsException> {
        if start < 0 || start > end || end > text.length() {
            return Err(IndexOutOfBoundsException::new(
                "StringBuilder::append: range not in the text",
            ));
        }
        Ok(self._append_int_int(text, start, end - start))
    }

    pub fn toString(&self) -> String {
        String::from(self.value.as_slice())
    }
}

impl CharSequence for StringBuilder {
    fn length(&self) -> i32 {
        StringBuilder::length(self)
    }

    fn charAt(&self, index: i32) -> u8 {
        StringBuilder::charAt(self, index)
    }

    fn subSequence(&self, start: i32, end: i32) -> Result<String, StringIndexOutOfBoundsException> {
        StringBuilder::subSequence(self, start, end)
    }

    fn toString(&self) -> String {
        StringBuilder::toString(self)
    }
}

impl Appendable for StringBuilder {
    fn append(&mut self, text: &String) -> Result<(), Exception> {
        StringBuilder::append(self, text);
        Ok(())
    }

    fn append_int_int(&mut self, text: &String, start: i32, end: i32) -> Result<(), Exception> {
        StringBuilder::append_int_int(self, text, start, end)?;
        Ok(())
    }

    fn append_char(&mut self, ch: u8) -> Result<(), Exception> {
        StringBuilder::append(self, ch);
        Ok(())
    }

    fn _asStringBuilder(&self) -> Option<&StringBuilder> {
        Some(self)
    }
}

/// The argument of `StringBuilder::append`, whose types are overloads in Java and
/// C++.
pub trait _Appended {
    fn _appendTo(&self, text: &mut Vec<u8>);
}

macro_rules! appendedText {
    ($($type:ty),*) => {
        $(
            impl _Appended for $type {
                fn _appendTo(&self, text: &mut Vec<u8>) {
                    let bytes: &[u8] = self.as_ref();
                    text.extend_from_slice(bytes.split(|&byte| byte == 0).next().unwrap_or(bytes));
                }
            }
        )*
    };
}

appendedText!(&str, &String, String, &[u8]);

macro_rules! appendedInteger {
    ($($type:ty),*) => {
        $(
            impl _Appended for $type {
                fn _appendTo(&self, text: &mut Vec<u8>) {
                    text.extend_from_slice(self.to_string().as_bytes());
                }
            }
        )*
    };
}

appendedInteger!(i32, u32, i64, u64, bool);

impl _Appended for u8 {
    fn _appendTo(&self, text: &mut Vec<u8>) {
        text.push(*self);
    }
}

impl _Appended for char {
    fn _appendTo(&self, text: &mut Vec<u8>) {
        text.extend_from_slice(self.encode_utf8(&mut [0; 4]).as_bytes());
    }
}

impl _Appended for f64 {
    fn _appendTo(&self, text: &mut Vec<u8>) {
        text.extend_from_slice(Double::toString(*self).c_str());
    }
}

impl _Appended for f32 {
    /// As C++, the text of the number as a `double`.
    fn _appendTo(&self, text: &mut Vec<u8>) {
        f64::from(*self)._appendTo(text);
    }
}
