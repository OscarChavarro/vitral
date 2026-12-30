use crate::java::lang::{Object, String};

/// Emulation of `java.lang.StackTraceElement`: a place of the source code, as a
/// trace of the calls shows it.
///
/// Rust port note: the exceptions of the port do not have a trace, so only the
/// program makes these objects.
#[derive(Clone)]
pub struct StackTraceElement {
    declaringClass: String,
    methodName: String,
    fileName: Option<String>,
    lineNumber: i32,
}

impl StackTraceElement {
    /// `fileName`: name of the file, or `None` when it is not known.
    /// `lineNumber`: line of the file, negative when it is not known, or -2 for a
    /// native method.
    pub fn new(declaringClass: &str, methodName: &str, fileName: Option<&str>, lineNumber: i32) -> StackTraceElement {
        StackTraceElement {
            declaringClass: String::from(declaringClass),
            methodName: String::from(methodName),
            fileName: fileName.map(String::from),
            lineNumber,
        }
    }

    pub fn getClassName(&self) -> &String {
        &self.declaringClass
    }

    pub fn getMethodName(&self) -> &String {
        &self.methodName
    }

    /// The name of the file, or `None` when it is not known.
    pub fn getFileName(&self) -> Option<&String> {
        self.fileName.as_ref()
    }

    pub fn getLineNumber(&self) -> i32 {
        self.lineNumber
    }

    pub fn isNativeMethod(&self) -> bool {
        self.lineNumber == -2
    }

    pub fn toString(&self) -> String {
        let mut text = self.declaringClass.clone() + "." + &self.methodName;
        match &self.fileName {
            _ if self.isNativeMethod() => text += "(Native Method)",
            None => text += "(Unknown Source)",
            Some(fileName) => {
                text += "(";
                text += fileName;
                if self.lineNumber >= 0 {
                    text += ":";
                    text += String::valueOf(self.lineNumber);
                }
                text += ")";
            }
        }
        text
    }
}

impl Object for StackTraceElement {
    fn equals(&self, other: &Self) -> bool {
        self.declaringClass == other.declaringClass
            && self.lineNumber == other.lineNumber
            && self.methodName == other.methodName
            && self.fileName == other.fileName
    }

    fn hashCode(&self) -> i32 {
        // As Java, with the names of the class loader and of the module, that are
        // null here, between the method and the file
        let fileHash = self.fileName.as_ref().map_or(0, String::hashCode);
        [self.methodName.hashCode(), 0, 0, 0, fileHash, self.lineNumber]
            .iter()
            .fold(self.declaringClass.hashCode(), |hash, &part| {
                hash.wrapping_mul(31).wrapping_add(part)
            })
    }
}
