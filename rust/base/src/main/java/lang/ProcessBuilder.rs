use std::ffi::OsStr;
use std::io::{BufReader, BufWriter, ErrorKind, Read, Write};
use std::os::unix::ffi::OsStrExt;
use std::os::unix::process::{CommandExt, ExitStatusExt};
use std::process::{Child, ChildStdin, ChildStdout, Command, ExitStatus, Stdio};

use crate::java::io::{_FileOpener, _inputStreamMethods, _outputStreamMethods, IOException, InputStream, OutputStream};
use crate::java::lang::{IllegalThreadStateException, Process, String};

/// Emulation of `java.lang.ProcessBuilder`. Deviation: the command is one command line, run
/// by `/bin/sh -c` (Java takes the program and its arguments as separate strings).
///
/// Rust port note: writing to a process that does not read its input any more gives an
/// `IOException`, as in Java, because the programs of Rust ignore the signal that ends the
/// ones of C++. Without `/bin/sh`, `start` gives the exception, and not a process that ends
/// with 127.
pub struct ProcessBuilder {
    commandLine: String,
    inputPipe: bool,
    outputPipe: bool,
}

/// Emulation of `ProcessBuilder.Redirect`: where a standard stream of the process goes.
pub struct ProcessBuilder_Redirect {
    pipe: bool,
}

impl ProcessBuilder_Redirect {
    /// A pipe to the `Process` streams (the default).
    pub const PIPE: ProcessBuilder_Redirect = ProcessBuilder_Redirect { pipe: true };

    /// The same stream as this process.
    pub const INHERIT: ProcessBuilder_Redirect = ProcessBuilder_Redirect { pipe: false };

    pub fn equals(&self, other: &ProcessBuilder_Redirect) -> bool {
        self.pipe == other.pipe
    }
}

/// The standard output of a child process, or an empty stream.
struct ProcessInputStream {
    handle: Option<BufReader<ChildStdout>>,
}

impl ProcessInputStream {
    fn read(&mut self) -> Result<i32, IOException> {
        let mut byte = [0];
        let count = self.read_bytes(&mut byte, 0, 1)?;
        Ok(if count == 1 { i32::from(byte[0]) } else { -1 })
    }

    /// As `fread`, waits until it has read all the bytes or the process ends its output. A
    /// range that is not in the buffer reads nothing.
    fn read_bytes(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> Result<i32, IOException> {
        let destination = usize::try_from(offset)
            .ok()
            .zip(usize::try_from(length).ok())
            .and_then(|(offset, length)| buffer.get_mut(offset..)?.get_mut(..length));
        let (Some(handle), Some(destination)) = (&mut self.handle, destination) else {
            return Ok(-1);
        };
        if destination.is_empty() {
            return Ok(0);
        }
        let mut count = 0;
        while count < destination.len() {
            match handle.read(&mut destination[count..]) {
                Ok(0) => break,
                Ok(part) => count += part,
                Err(error) if error.kind() == ErrorKind::Interrupted => {}
                Err(error) => return Err(IOException::new(_FileOpener::_errorText(&error))),
            }
        }
        Ok(if count == 0 { -1 } else { count as i32 })
    }

    fn close(&mut self) -> Result<(), IOException> {
        self.handle = None;
        Ok(())
    }
}

impl InputStream for ProcessInputStream {
    _inputStreamMethods!();
}

/// The standard input of a child process, or a stream that discards.
struct ProcessOutputStream {
    handle: Option<BufWriter<ChildStdin>>,
}

impl ProcessOutputStream {
    fn write(&mut self, value: i32) -> Result<(), IOException> {
        self.write_bytes(&[value as u8], 0, 1)
    }

    fn write_bytes(&mut self, buffer: &[u8], offset: i32, length: i32) -> Result<(), IOException> {
        let bytes = &buffer[offset as usize..][..length as usize];
        self.apply(|handle| handle.write_all(bytes))
    }

    fn flush(&mut self) -> Result<(), IOException> {
        self.apply(|handle| handle.flush())
    }

    fn close(&mut self) -> Result<(), IOException> {
        let result = self.flush();
        self.handle = None;
        result
    }

    fn apply(
        &mut self,
        action: impl FnOnce(&mut BufWriter<ChildStdin>) -> std::io::Result<()>,
    ) -> Result<(), IOException> {
        match &mut self.handle {
            Some(handle) => action(handle).map_err(|error| IOException::new(_FileOpener::_errorText(&error))),
            None => Ok(()),
        }
    }
}

impl OutputStream for ProcessOutputStream {
    _outputStreamMethods!();
}

/// A child process of `/bin/sh -c`.
struct ShellProcess {
    child: Child,
    ended: bool,
    exitCode: i32,
    input: ProcessInputStream,
    output: ProcessOutputStream,
}

impl ShellProcess {
    fn new(mut child: Child) -> ShellProcess {
        let input = child.stdout.take().map(BufReader::new);
        let output = child.stdin.take().map(BufWriter::new);
        ShellProcess {
            child,
            ended: false,
            exitCode: -1,
            input: ProcessInputStream { handle: input },
            output: ProcessOutputStream { handle: output },
        }
    }

    /// `status`: `None` when the system does not know the process.
    fn end(&mut self, status: Option<ExitStatus>) {
        self.ended = true;
        if let Some(status) = status {
            self.exitCode = status
                .code()
                .or(status.signal().map(|signal| 128 + signal))
                .unwrap_or(-1);
        }
    }
}

impl Process for ShellProcess {
    fn getInputStream(&mut self) -> &mut dyn InputStream {
        &mut self.input
    }

    fn getOutputStream(&mut self) -> &mut dyn OutputStream {
        &mut self.output
    }

    fn waitFor(&mut self) -> i32 {
        // As pclose: the process sees the end of its input. It may have ended before it read
        // all of it
        let _ = self.output.close();
        let _ = self.input.close();
        if !self.ended {
            let status = self.child.wait().ok();
            self.end(status);
        }
        self.exitCode
    }

    fn exitValue(&mut self) -> Result<i32, IllegalThreadStateException> {
        if !self.ended {
            match self.child.try_wait() {
                Ok(None) => return Err(IllegalThreadStateException::new("process has not exited")),
                status => self.end(status.unwrap_or(None)),
            }
        }
        Ok(self.exitCode)
    }

    /// The standard library only has `SIGKILL`, which does not let a process end by itself,
    /// so the signal is sent by the shell; if there is no shell, it is that one. The number
    /// of the process is not reused, because nobody waited for it.
    fn destroy(&mut self) {
        if self.ended {
            return;
        }
        let sent = Command::new(SHELL)
            .arg("-c")
            .arg(format!("kill -TERM {}", self.child.id()))
            .stdin(Stdio::null())
            .stdout(Stdio::null())
            .stderr(Stdio::null())
            .status();
        if sent.is_err() {
            // It fails when the process ended
            let _ = self.child.kill();
        }
    }
}

impl Drop for ShellProcess {
    fn drop(&mut self) {
        self.waitFor();
    }
}

const SHELL: &str = "/bin/sh";

impl ProcessBuilder {
    pub fn new(command: impl AsRef<[u8]>) -> ProcessBuilder {
        ProcessBuilder {
            commandLine: String::from(command.as_ref()),
            inputPipe: true,
            outputPipe: true,
        }
    }

    /// Sets where the standard input of the process comes from.
    pub fn redirectInput(&mut self, source: &ProcessBuilder_Redirect) -> &mut ProcessBuilder {
        self.inputPipe = source.equals(&ProcessBuilder_Redirect::PIPE);
        self
    }

    /// Sets where the standard output of the process goes.
    pub fn redirectOutput(&mut self, destination: &ProcessBuilder_Redirect) -> &mut ProcessBuilder {
        self.outputPipe = destination.equals(&ProcessBuilder_Redirect::PIPE);
        self
    }

    /// Starts the command (its standard error is always inherited). An error when the
    /// process cannot be started.
    pub fn start(&self) -> Result<Box<dyn Process>, IOException> {
        if self.commandLine.isEmpty() {
            return Err(IOException::new("ProcessBuilder: empty command"));
        }
        let streamOf = |isPipe: bool| if isPipe { Stdio::piped() } else { Stdio::inherit() };
        // What this process wrote goes before what the child writes. There is nobody to tell
        // the error to
        let _ = std::io::stdout().flush();
        let child = Command::new(SHELL)
            .arg0("sh")
            .arg("-c")
            .arg(OsStr::from_bytes(self.commandLine.c_str()))
            .stdin(streamOf(self.inputPipe))
            .stdout(streamOf(self.outputPipe))
            .spawn()
            .map_err(|_| IOException::new("ProcessBuilder: cannot start a process"))?;
        Ok(Box::new(ShellProcess::new(child)))
    }
}
