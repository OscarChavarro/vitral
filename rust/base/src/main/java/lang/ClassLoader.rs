use std::sync::{LazyLock, Mutex, MutexGuard, PoisonError};

use crate::java::lang::{Class, ClassNotFoundException, String};
use crate::java::util::HashMap;

/// Emulation of `java.lang.ClassLoader`: gives the description of a class from its
/// name.
///
/// There are no classes to load, so it knows the ones that the program registers.
pub struct ClassLoader {
    registry: Mutex<HashMap<String, &'static Class>>,
}

impl ClassLoader {
    pub fn new() -> ClassLoader {
        ClassLoader {
            registry: Mutex::new(HashMap::new()),
        }
    }

    fn getRegistry(&self) -> MutexGuard<'_, HashMap<String, &'static Class>> {
        self.registry.lock().unwrap_or_else(PoisonError::into_inner)
    }

    /// Makes a class known by its name.
    pub fn registerClass(&self, typeRef: &'static Class) {
        self.getRegistry().put(typeRef.getName(), typeRef);
    }

    /// The description given to `registerClass`, or an error when no class was
    /// registered with the name.
    pub fn loadClass(&self, name: impl AsRef<[u8]>) -> Result<&'static Class, ClassNotFoundException> {
        self.getRegistry()
            .get(&String::from(name.as_ref()))
            .copied()
            .ok_or_else(|| ClassNotFoundException::new(name))
    }

    /// The class loader of the program, always the same one.
    pub fn getSystemClassLoader() -> &'static ClassLoader {
        static SYSTEM_CLASS_LOADER: LazyLock<ClassLoader> = LazyLock::new(ClassLoader::new);
        &SYSTEM_CLASS_LOADER
    }
}

impl Default for ClassLoader {
    fn default() -> Self {
        ClassLoader::new()
    }
}
