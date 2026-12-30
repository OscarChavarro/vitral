use std::sync::Arc;

use crate::java::lang::String;

/// Emulation of `java.lang.reflect.Method`: a method of a class with its name.
///
/// Rust port note: Rust can not find the methods of a class, so the program gives a
/// function that calls it, with the target as the first argument. Several
/// arguments are a tuple `A`. An exception of the method is part of the result `R`
/// (Java throws an `InvocationTargetException` with it as its cause).
pub struct Method<T, R, A = ()> {
    name: String,
    invoker: Arc<dyn Fn(&mut T, A) -> R + Send + Sync>,
}

impl<T, R, A> Method<T, R, A> {
    pub fn new(name: impl AsRef<[u8]>, function: impl Fn(&mut T, A) -> R + Send + Sync + 'static) -> Method<T, R, A> {
        Method {
            name: String::from(name.as_ref()),
            invoker: Arc::new(function),
        }
    }

    pub fn getName(&self) -> &String {
        &self.name
    }

    pub fn invoke(&self, target: &mut T, arguments: A) -> R {
        (self.invoker)(target, arguments)
    }
}
