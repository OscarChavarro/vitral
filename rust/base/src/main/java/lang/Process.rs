use crate::java::io::{InputStream, OutputStream};
use crate::java::lang::IllegalThreadStateException;

/// Emulation of `java.lang.Process`: a child process started by `ProcessBuilder::start`.
/// The caller owns it; dropping it closes its streams and waits for the process, as
/// `pclose` does.
pub trait Process: Send {
    /// The standard output of the process (an empty stream when it is not redirected to a
    /// pipe).
    fn getInputStream(&mut self) -> &mut dyn InputStream;

    /// The standard input of the process (a stream that discards its bytes when it is not
    /// redirected to a pipe).
    fn getOutputStream(&mut self) -> &mut dyn OutputStream;

    /// Closes the streams, waits for the process to end and gives its exit value.
    fn waitFor(&mut self) -> i32;

    /// The exit value of the ended process. An error when it has not ended.
    fn exitValue(&mut self) -> Result<i32, IllegalThreadStateException>;

    /// Asks the process to end (`SIGTERM`).
    fn destroy(&mut self);
}
