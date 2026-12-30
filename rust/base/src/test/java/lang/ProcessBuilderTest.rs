use vitral_base::java::io::IOException;
use vitral_base::java::lang::{ProcessBuilder, ProcessBuilder_Redirect, Thread};

#[test]
fn PipesBothStandardStreams() {
    // Arrange
    let builder = ProcessBuilder::new("tr a-z A-Z");
    let mut process = builder.start().unwrap();
    process.getOutputStream().write_bytes(b"abc\n", 0, 4).unwrap();
    process.getOutputStream().close().unwrap();
    let mut buffer = [0; 16];
    let mut count = 0;

    // Action
    loop {
        let read = process
            .getInputStream()
            .read_bytes(&mut buffer, count, 16 - count)
            .unwrap();
        if read <= 0 {
            break;
        }
        count += read;
    }

    // Assert
    assert_eq!(4, count);
    assert_eq!(b'A', buffer[0]);
    assert_eq!(b'C', buffer[2]);

    // Action
    let exitCode = process.waitFor();

    // Assert
    assert_eq!(0, exitCode);

    // Action
    let exitValue = process.exitValue().unwrap();

    // Assert
    assert_eq!(0, exitValue);
}

#[test]
fn ExitValueOfTheCommand() {
    // Arrange
    let mut builder = ProcessBuilder::new("exit 3");
    builder.redirectInput(&ProcessBuilder_Redirect::INHERIT);
    let mut process = builder.start().unwrap();

    // Action
    let readValue = process.getInputStream().read().unwrap();

    // Assert
    assert_eq!(-1, readValue);

    // Action
    let exitCode = process.waitFor();

    // Assert
    assert_eq!(3, exitCode);
}

#[test]
fn EmptyCommandIsRejected() {
    // Action
    let result: Result<_, IOException> = ProcessBuilder::new("").start();

    // Assert
    assert!(result.is_err());
}

#[test]
fn ExitValueOfARunningProcessThrows() {
    // Arrange
    let mut builder = ProcessBuilder::new("cat");
    builder.redirectInput(&ProcessBuilder_Redirect::PIPE);
    builder.redirectOutput(&ProcessBuilder_Redirect::PIPE);
    let mut process = builder.start().unwrap();

    // Action / Assert
    // It waits for its input
    assert!(process.exitValue().is_err());
    process.getOutputStream().flush().unwrap();
    process.getOutputStream().close().unwrap();
    assert_eq!(0, process.waitFor());
    assert_eq!(0, process.exitValue().unwrap());
}

#[test]
fn ExitValueOfAnEndedProcessDoesNotNeedWaitFor() {
    // Arrange
    let mut process = ProcessBuilder::new("exit 3").start().unwrap();

    // Action
    let value = loop {
        match process.exitValue() {
            Ok(value) => break value,
            Err(_) => Thread::sleep(1),
        }
    };

    // Assert
    assert_eq!(3, value);
}

/// As in Java, 128 plus the number of the signal
#[test]
fn DestroyEndsTheProcess() {
    // Arrange
    let mut builder = ProcessBuilder::new("exec cat");
    builder.redirectInput(&ProcessBuilder_Redirect::PIPE);
    let mut process = builder.start().unwrap();

    // Action
    process.destroy();
    let value = process.waitFor();
    process.destroy();

    // Assert
    assert_eq!(128 + 15, value);
}

/// The signal is one that the process can take
#[test]
fn DestroyLetsTheProcessEndByItself() {
    // Arrange
    let mut process = ProcessBuilder::new("trap 'echo end; exit 7' TERM; echo ready; while :; do sleep 0.01; done")
        .start()
        .unwrap();
    let mut buffer = [0; 6];
    process.getInputStream().read_bytes(&mut buffer, 0, 6).unwrap();

    // Action
    process.destroy();
    let count = process.getInputStream().read_bytes(&mut buffer, 0, 4).unwrap();

    // Assert
    assert_eq!(4, count);
    assert_eq!(b"end\ny\n", &buffer);
    assert_eq!(7, process.waitFor());
}

#[test]
fn ReadsOfNothing() {
    // Arrange
    let mut builder = ProcessBuilder::new("echo text");
    builder.redirectOutput(&ProcessBuilder_Redirect::PIPE);
    let mut process = builder.start().unwrap();
    let mut buffer = [0; 8];

    // Action
    let withoutLength = process.getInputStream().read_bytes(&mut buffer, 0, 0).unwrap();
    let outsideOfTheBuffer = process.getInputStream().read_bytes(&mut buffer, 6, 4).unwrap();
    let first = process.getInputStream().read().unwrap();

    // Assert
    assert_eq!(0, withoutLength);
    assert_eq!(-1, outsideOfTheBuffer);
    assert_eq!(i32::from(b't'), first);
    assert_eq!(0, process.waitFor());
}

#[test]
fn StreamsThatAreNotPipesAreEmptyAndDiscard() {
    // Arrange
    let mut builder = ProcessBuilder::new("exit 0");
    builder.redirectInput(&ProcessBuilder_Redirect::INHERIT);
    builder.redirectOutput(&ProcessBuilder_Redirect::INHERIT);
    let mut process = builder.start().unwrap();

    // Action
    let read = process.getInputStream().read().unwrap();
    let written = process.getOutputStream().write_bytes(b"lost", 0, 4);
    process.waitFor();
    let afterTheEnd = process.getOutputStream().write(1);

    // Assert
    assert_eq!(-1, read);
    assert!(written.is_ok());
    assert!(afterTheEnd.is_ok());
}

/// As in Java, and unlike C++, where a signal ends the program
#[test]
fn WritingToAProcessThatDoesNotReadGivesAnException() {
    // Arrange
    let mut process = ProcessBuilder::new("exec 0<&-; echo closed").start().unwrap();
    process.getInputStream().read().unwrap();

    // Action: a process that another test is starting may have the pipe for a moment
    let mut result = Ok(());
    for _ in 0..1000 {
        process.getOutputStream().write(1).unwrap();
        result = process.getOutputStream().flush();
        if result.is_err() {
            break;
        }
        Thread::sleep(1);
    }

    // Assert
    assert!(result.is_err());
    assert_eq!(0, process.waitFor());
}
