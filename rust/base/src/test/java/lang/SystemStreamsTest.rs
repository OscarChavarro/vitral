use std::io::{Read, Write};
use std::process::{Command, Stdio};

use vitral_base::java::io::{BufferedReader, FileOutputStream, InputStreamReader};
use vitral_base::java::lang::System;

/// Name of the variable with what `childProgram` has to do.
const TASK: &str = "VITRAL_TEST_CHILD";

/// Another process of this program, that only runs `childProgram`.
fn child(task: &str) -> Command {
    let mut command = Command::new(std::env::current_exe().unwrap());
    command
        .args(["java::lang::SystemStreamsTest::childProgram", "--exact", "--nocapture"])
        .env(TASK, task)
        .stdin(Stdio::piped())
        .stdout(Stdio::piped())
        .stderr(Stdio::piped());
    command
}

/// It is not a test, but the program that the tests of this file run.
#[test]
fn childProgram() {
    let Ok(task) = std::env::var(TASK) else {
        return;
    };
    match task.as_str() {
        "echo" => loop {
            // Each byte is answered before the next one arrives
            let c = System::r#in().read().unwrap();
            if c < 0 {
                System::exit(0);
            }
            System::out().write(c + 1);
        },
        "print" => {
            System::out().print("one ");
            System::err().println("problem");
            System::out().printf("%d %s", &[&2, &"three"]);
            System::out().println_void();
            let mut reader = BufferedReader::new(InputStreamReader::new(System::r#in()));
            while let Some(line) = reader.readLine().unwrap() {
                System::out().println(line);
            }
            System::exit(3);
        }
        name => {
            let output = FileOutputStream::new(name).unwrap();
            output.write(i32::from(b'x')).unwrap();
            System::exit(0);
        }
    }
}

/// What is after the last line of the test program.
fn afterHeader(text: &[u8]) -> &[u8] {
    let header = b"running 1 test\n";
    let start = text.windows(header.len()).position(|part| part == header).unwrap();
    &text[start + header.len()..]
}

#[test]
fn inputGivesEachByteAsItArrives() {
    // Arrange
    let mut child = child("echo").spawn().unwrap();
    let mut input = child.stdin.take().unwrap();
    let mut output = child.stdout.take().unwrap();
    let mut header = vec![0; b"\nrunning 1 test\n".len()];
    output.read_exact(&mut header).unwrap();
    assert_eq!(b"\nrunning 1 test\n", header.as_slice());

    // Act / Assert
    for byte in b"abc" {
        let mut answer = [0];
        input.write_all(&[*byte]).unwrap();
        output.read_exact(&mut answer).unwrap();
        assert_eq!(byte + 1, answer[0]);
    }
    drop(input);
    assert_eq!(Some(0), child.wait().unwrap().code());
}

#[test]
fn outputAndErrorAreTheOnesOfTheProcess() {
    // Arrange
    let mut child = child("print").spawn().unwrap();
    child.stdin.take().unwrap().write_all(b"four\r\nfive").unwrap();

    // Act
    let output = child.wait_with_output().unwrap();

    // Assert
    assert_eq!(Some(3), output.status.code());
    assert_eq!(b"one 2 three\nfour\nfive\n", afterHeader(&output.stdout));
    assert_eq!(b"problem\n", output.stderr.as_slice());
}

/// The bytes that an open file stream keeps are written by `exit`.
#[test]
fn exitWritesTheOpenFiles() {
    // Arrange
    let path = std::env::temp_dir().join(format!("vitralExit{}", std::process::id()));

    // Act
    let output = child(path.to_str().unwrap()).output().unwrap();

    // Assert
    assert_eq!(Some(0), output.status.code());
    assert_eq!(b"x", std::fs::read(&path).unwrap().as_slice());
    std::fs::remove_file(&path).unwrap();
}
