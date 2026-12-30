use std::any::Any;
use std::fmt;

use crate::java::lang::{Class, String};

/// What an exception holds, in one block of memory.
struct Content {
    classRef: &'static Class,
    message: String,
    cause: Option<Throwable>,
    detail: Option<Box<dyn Any + Send + Sync>>,
}

/// Emulation of `java.lang.Throwable`, root of the exceptions returned by the
/// port.
///
/// Rust port note: Rust has no exceptions, so they are the `Err` of a `Result`.
/// Each class of Java is a type declared with the macro `throwable!`, which
/// only wraps a `Throwable`. The class with which the exception was made stays in
/// it when `?` changes its type to one of its superclasses, so
/// `isInstanceOf::<EOFException>()` is the `instanceof` of Java.
pub struct Throwable {
    content: Box<Content>,
}

impl Throwable {
    /// Internal to `throwable!`: makes an exception of the class `T`.
    pub fn _make<T: ThrowableType>(message: String) -> Throwable {
        Throwable {
            content: Box::new(Content {
                classRef: T::_class(),
                message,
                cause: None,
                detail: None,
            }),
        }
    }

    /// Internal to the exceptions with more data than a message.
    pub fn _setDetail<D: Any + Send + Sync>(&mut self, detail: D) {
        self.content.detail = Some(Box::new(detail));
    }

    /// Internal to the exceptions with more data than a message.
    pub fn _getDetail<D: Any + Send + Sync>(&self) -> Option<&D> {
        self.content.detail.as_ref()?.downcast_ref::<D>()
    }
}

impl ThrowableType for Throwable {
    fn _class() -> &'static Class {
        static CLASS: Class = Class::_new("java.lang.Throwable", None);
        &CLASS
    }

    fn _fromThrowable(throwable: Throwable) -> Throwable {
        throwable
    }

    fn _asThrowable(&self) -> &Throwable {
        self
    }

    fn _intoThrowable(self) -> Throwable {
        self
    }
}

impl fmt::Display for Throwable {
    fn fmt(&self, formatter: &mut fmt::Formatter<'_>) -> fmt::Result {
        formatter.write_str(self.content.classRef._getNameText())?;
        if !self.content.message.isEmpty() {
            write!(formatter, ": {}", self.content.message)?;
        }
        Ok(())
    }
}

impl fmt::Debug for Throwable {
    fn fmt(&self, formatter: &mut fmt::Formatter<'_>) -> fmt::Result {
        fmt::Display::fmt(self, formatter)?;
        if let Some(cause) = &self.content.cause {
            write!(formatter, ", caused by {cause:?}")?;
        }
        Ok(())
    }
}

impl std::error::Error for Throwable {}

/// The methods of all the exceptions: those of `java.lang.Throwable`.
pub trait ThrowableType: Sized {
    /// Description of the class.
    fn _class() -> &'static Class;

    /// The same exception with this type; its class does not change.
    fn _fromThrowable(throwable: Throwable) -> Self;

    fn _asThrowable(&self) -> &Throwable;

    fn _intoThrowable(self) -> Throwable;

    /// The message given at construction time.
    fn getMessage(&self) -> &String {
        &self._asThrowable().content.message
    }

    fn getCause(&self) -> Option<&Throwable> {
        self._asThrowable().content.cause.as_ref()
    }

    /// The exception with its cause.
    fn initCause<C: ThrowableType>(self, cause: C) -> Self {
        let mut throwable = self._intoThrowable();
        throwable.content.cause = Some(cause._intoThrowable());
        Self::_fromThrowable(throwable)
    }

    /// The class with which the exception was made.
    fn getClass(&self) -> &'static Class {
        self._asThrowable().content.classRef
    }

    /// The `instanceof` of Java.
    fn isInstanceOf<T: ThrowableType>(&self) -> bool {
        T::_class().isAssignableFrom(self.getClass())
    }

    /// The `catch` of Java: the exception as `T`, or itself when it is not one.
    fn cast<T: ThrowableType>(self) -> Result<T, Self> {
        if self.isInstanceOf::<T>() {
            Ok(T::_fromThrowable(self._intoThrowable()))
        } else {
            Err(self)
        }
    }
}

/// Declares the class of an exception: its comment and name, its name in Java,
/// its superclass and the superclasses of this one, up to `Throwable`. The last
/// ones are for `?`, which converts an exception only to its superclasses.
///
/// `X::new(message)` makes it with a message, and `X::default()` without it.
#[macro_export]
macro_rules! throwable {
    ($(#[$attribute:meta])* $name:ident, $javaName:expr, $superclass:ident $(, $ancestor:ident)*) => {
        $(#[$attribute])*
        pub struct $name($crate::java::lang::Throwable);

        impl $name {
            pub fn new(message: impl AsRef<[u8]>) -> Self {
                Self($crate::java::lang::Throwable::_make::<Self>(
                    $crate::java::lang::String::from(message.as_ref()),
                ))
            }
        }

        impl Default for $name {
            fn default() -> Self {
                Self::new("")
            }
        }

        impl $crate::java::lang::ThrowableType for $name {
            fn _class() -> &'static $crate::java::lang::Class {
                static CLASS: ::std::sync::LazyLock<$crate::java::lang::Class> =
                    ::std::sync::LazyLock::new(|| {
                        $crate::java::lang::Class::_new(
                            $javaName,
                            Some(<$superclass as $crate::java::lang::ThrowableType>::_class()),
                        )
                    });
                &CLASS
            }

            fn _fromThrowable(throwable: $crate::java::lang::Throwable) -> Self {
                Self(throwable)
            }

            fn _asThrowable(&self) -> &$crate::java::lang::Throwable {
                &self.0
            }

            fn _intoThrowable(self) -> $crate::java::lang::Throwable {
                self.0
            }
        }

        impl ::std::fmt::Display for $name {
            fn fmt(&self, formatter: &mut ::std::fmt::Formatter<'_>) -> ::std::fmt::Result {
                ::std::fmt::Display::fmt(&self.0, formatter)
            }
        }

        impl ::std::fmt::Debug for $name {
            fn fmt(&self, formatter: &mut ::std::fmt::Formatter<'_>) -> ::std::fmt::Result {
                ::std::fmt::Debug::fmt(&self.0, formatter)
            }
        }

        impl ::std::error::Error for $name {}

        $crate::throwable!(@from $name, $superclass);
        $( $crate::throwable!(@from $name, $ancestor); )*
    };
    (@from $name:ident, $ancestor:ident) => {
        impl From<$name> for $ancestor {
            fn from(exception: $name) -> Self {
                <$ancestor as $crate::java::lang::ThrowableType>::_fromThrowable(exception.0)
            }
        }
    };
}
