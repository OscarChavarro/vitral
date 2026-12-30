use std::fs::File;
use std::os::fd::AsFd;
use std::sync::{LazyLock, Mutex, MutexGuard, PoisonError};
use std::time::{Instant, SystemTime, UNIX_EPOCH};

use crate::java::io::{FileInputStream, FileOutputStream, PrintStream};
use crate::java::lang::String;
use crate::java::nio::channels::FileChannel;
use crate::java::util::TreeMap;

/// Emulation of `java.lang.System`.
///
/// Rust port note: the standard streams are functions: `System::out().println("text")`.
/// They use duplicates of the descriptors of the process, without a buffer, so what is
/// printed is given to the system at once, and mixes well with `println!` and with the
/// programs that share them. Closing one does not close the descriptor of the process. As
/// in Java, writing to a pipe that nobody reads is an error for `checkError`.
pub struct System;

/// The origin of `nanoTime`.
static START: LazyLock<Instant> = LazyLock::new(Instant::now);

static PROPERTIES: LazyLock<Mutex<TreeMap<String, String>>> = LazyLock::new(|| Mutex::new(TreeMap::new()));

fn properties() -> MutexGuard<'static, TreeMap<String, String>> {
    PROPERTIES.lock().unwrap_or_else(PoisonError::into_inner)
}

static IN: LazyLock<FileInputStream> = LazyLock::new(|| FileInputStream::new_FILE(duplicate(std::io::stdin())));

static OUT: LazyLock<PrintStream<FileOutputStream>> = LazyLock::new(|| printer(duplicate(std::io::stdout())));

static ERR: LazyLock<PrintStream<FileOutputStream>> = LazyLock::new(|| printer(duplicate(std::io::stderr())));

/// The file of a standard stream, or `None` when the process does not have it.
fn duplicate(standard: impl AsFd) -> Option<File> {
    standard.as_fd().try_clone_to_owned().ok().map(File::from)
}

/// With autoflush, as the ones of Java.
fn printer(file: Option<File>) -> PrintStream<FileOutputStream> {
    PrintStream::new_boolean(FileOutputStream::new_FILE(file), true)
}

impl System {
    /// The standard input. `read_bytes` waits until it has read all the bytes or the
    /// input ends; `read` gives each byte as soon as it arrives.
    pub fn r#in() -> &'static FileInputStream {
        &IN
    }

    /// The standard output.
    pub fn out() -> &'static PrintStream<FileOutputStream> {
        &OUT
    }

    /// The standard error output.
    pub fn err() -> &'static PrintStream<FileOutputStream> {
        &ERR
    }

    /// Ends the process, after writing what the open file streams keep.
    pub fn exit(status: i32) -> ! {
        FileChannel::_flushAll();
        std::process::exit(status)
    }

    /// A clock that only measures times between two calls.
    pub fn nanoTime() -> i64 {
        START.elapsed().as_nanos() as i64
    }

    pub fn currentTimeMillis() -> i64 {
        SystemTime::now()
            .duration_since(UNIX_EPOCH)
            .map_or(0, |elapsed| elapsed.as_millis() as i64)
    }

    /// The value of the variable `name` of the environment, or an empty string if
    /// it is not set (Java returns null).
    pub fn getenv(name: impl AsRef<[u8]>) -> String {
        std::env::var_os(&*String::from(name.as_ref())._asStr())
            .map_or(String::new(), |value| String::from(value.as_encoded_bytes()))
    }

    /// The value of the system property `key`, or an empty string if it is not set
    /// (Java returns null).
    pub fn getProperty(key: impl AsRef<[u8]>) -> String {
        System::getProperty_String(key, "")
    }

    /// As `getProperty`, with the value for a property that is not set.
    pub fn getProperty_String(key: impl AsRef<[u8]>, defaultValue: impl AsRef<[u8]>) -> String {
        properties()
            .get(&String::from(key.as_ref()))
            .cloned()
            .unwrap_or_else(|| String::from(defaultValue.as_ref()))
    }

    /// Sets a system property (as `-Dkey=value` does in Java). Gives its previous
    /// value, or an empty string if it was not set (Java returns null).
    pub fn setProperty(key: impl AsRef<[u8]>, value: impl AsRef<[u8]>) -> String {
        properties()
            .put(String::from(key.as_ref()), String::from(value.as_ref()))
            .orElse(String::new())
    }
}
