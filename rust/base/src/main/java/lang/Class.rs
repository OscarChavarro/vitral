use std::borrow::Cow;

use crate::java::lang::String;

/// Emulation of `java.lang.Class`: the name of a class and its superclass, as the
/// program describes them.
///
/// Rust port note: Rust does not give these data. The exceptions have a
/// description, and the other classes only when a `ClassLoader` knows them. The
/// descriptions are constants of the program, so they live until its end.
pub struct Class {
    name: Cow<'static, str>,
    superclassRef: Option<&'static Class>,
}

impl Class {
    /// `name`: name of the class, with its packages separated by dots.
    /// `superclassRef`: description of the superclass, or `None`.
    pub fn new(name: impl AsRef<str>, superclassRef: Option<&'static Class>) -> Class {
        Class {
            name: Cow::Owned(name.as_ref().to_owned()),
            superclassRef,
        }
    }

    /// As `new`, for constants.
    pub const fn _new(name: &'static str, superclassRef: Option<&'static Class>) -> Class {
        Class {
            name: Cow::Borrowed(name),
            superclassRef,
        }
    }

    pub fn getName(&self) -> String {
        String::from(self._getNameText())
    }

    pub fn _getNameText(&self) -> &str {
        &self.name
    }

    /// The name without packages.
    pub fn getSimpleName(&self) -> String {
        String::from(self.name.rsplit('.').next().unwrap_or(""))
    }

    /// The superclass, or `None` for the root of a hierarchy.
    pub fn getSuperclass(&self) -> Option<&'static Class> {
        self.superclassRef
    }

    /// True if `other` is this class or one of its subclasses.
    pub fn isAssignableFrom(&self, other: &Class) -> bool {
        let mut class = Some(other);
        while let Some(current) = class {
            if std::ptr::eq(current, self) {
                return true;
            }
            class = current.superclassRef;
        }
        false
    }
}
