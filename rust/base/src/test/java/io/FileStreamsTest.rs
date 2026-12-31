use std::io::Write;
use std::os::fd::OwnedFd;
use std::time::{Duration, UNIX_EPOCH};

use vitral_base::java::io::{
    File, FileInputStream, FileNotFoundException, FileOutputStream, FileReader, IOException, InputStream,
};
use vitral_base::java::lang::{Exception, IllegalArgumentException, IndexOutOfBoundsException, ThrowableType};
use vitral_base::java::nio::channels::ClosedChannelException;

use super::TemporaryFile::TemporaryFile;

// Files that are read and written through streams, as in `java.io`.

/// The class of the exception of a failed operation.
fn failsWith<T: ThrowableType>(result: Result<impl Sized, impl ThrowableType>) -> bool {
    result.err().is_some_and(|exception| exception.isInstanceOf::<T>())
}

#[test]
fn inputSkipsAndTellsWhatIsAvailable() {
    // Arrange
    let temporary = TemporaryFile::new();
    temporary.write(&[10, 20, 30, 40, 50]);
    let input = FileInputStream::new(temporary.name()).unwrap();

    // Act / Assert
    assert_eq!(5, input.available().unwrap());
    assert_eq!(3, input.skip(3).unwrap());
    assert_eq!(2, input.available().unwrap());
    assert_eq!(40, input.read().unwrap());
    assert_eq!(-2, input.skip(-2).unwrap());
    assert_eq!(30, input.read().unwrap());
    assert!(failsWith::<IOException>(input.skip(-10)));

    // Act
    // As in Java, it is possible to go beyond the end
    input.skip(100).unwrap();

    // Assert
    assert_eq!(0, input.available().unwrap());
    assert_eq!(-1, input.read().unwrap());
}

/// In a pipe `available` is always 0, and nothing more than what is asked for is read.
#[test]
fn availableInAPipe() {
    // Arrange
    let (reader, mut writer) = std::io::pipe().unwrap();
    let mut other = reader.try_clone().unwrap();
    let mut buffer = [0; 8];
    let input = FileInputStream::new_FILE(Some(std::fs::File::from(OwnedFd::from(reader))));

    // Act
    let atStart = input.available().unwrap();
    writer.write_all(b"hello").unwrap();
    let arrived = input.available().unwrap();
    let first = input.read().unwrap();
    let mut second = [0];
    std::io::Read::read_exact(&mut other, &mut second).unwrap();
    writer.write_all(b"ab").unwrap();
    let count = input.read_bytes(&mut buffer, 0, 5).unwrap();
    drop(writer);

    // Assert
    assert_eq!(0, atStart);
    assert_eq!(0, arrived);
    assert_eq!(i32::from(b'h'), first);
    assert_eq!(b"e", &second);
    assert_eq!(5, count);
    assert_eq!(b"lloab", &buffer[..5]);
    assert_eq!(0, input.available().unwrap());
    assert_eq!(-1, input.read().unwrap());
    assert!(failsWith::<IOException>(input.skip(1)));
    assert!(failsWith::<IOException>(input.getChannel().position()));
}

/// The end is not remembered: a file may grow, and a terminal may give more.
#[test]
fn readingContinuesAfterTheEnd() {
    // Arrange
    let temporary = TemporaryFile::new();
    let output = FileOutputStream::new(temporary.name()).unwrap();
    let input = FileInputStream::new(temporary.name()).unwrap();

    // Act
    let end = input.read().unwrap();
    output.write(5).unwrap();
    let beforeFlush = input.read().unwrap();
    output.flush().unwrap();
    let afterFlush = input.read().unwrap();

    // Assert
    assert_eq!(-1, end);
    assert_eq!(-1, beforeFlush);
    assert_eq!(5, afterFlush);
}

#[test]
fn lastModifiedIsInMilliseconds() {
    // Arrange
    let temporary = TemporaryFile::new();
    let file = std::fs::OpenOptions::new().write(true).open(temporary.name()).unwrap();

    // Act / Assert
    file.set_modified(UNIX_EPOCH + Duration::new(1234567890, 987654321))
        .unwrap();
    assert_eq!(1234567890987, File::new(temporary.name()).lastModified());
    file.set_modified(UNIX_EPOCH - Duration::new(1, 500_000)).unwrap();
    assert_eq!(-1001, File::new(temporary.name()).lastModified());
    assert_eq!(0, File::new("/nonexistent/vitral/file").lastModified());
    assert_eq!(0, File::new("").lastModified());
}

#[test]
fn invalidReads() {
    // Arrange
    let temporary = TemporaryFile::new();
    let mut buffer = [0; 2];
    temporary.write(&[10, 20]);
    let input = FileInputStream::new(temporary.name()).unwrap();

    // Act / Assert
    assert_eq!(0, input.read_bytes(&mut buffer, 0, 0).unwrap());
    for (offset, length) in [(-1, 1), (0, -1), (1, 2), (3, 0)] {
        assert!(failsWith::<IndexOutOfBoundsException>(input.read_bytes(
            &mut buffer,
            offset,
            length
        )));
    }
}

/// The byte 0 of the memory of a process can not be read.
#[test]
fn errorsOfReadingAreExceptions() {
    // Arrange
    if !File::new("/proc/self/mem").canRead() {
        eprintln!("/proc/self/mem is not available");
        return;
    }
    let mut buffer = [0; 2];
    let input = FileInputStream::new("/proc/self/mem").unwrap();

    // Act / Assert
    assert!(failsWith::<IOException>(input.read()));
    assert!(failsWith::<IOException>(input.read_bytes(&mut buffer, 0, 2)));
}

/// The device /dev/full does not accept any byte.
#[test]
fn errorsOfWritingAreExceptions() {
    // Arrange
    if !File::new("/dev/full").canWrite() {
        eprintln!("/dev/full is not available");
        return;
    }
    let bytes = [1, 2];

    // Act / Assert
    {
        let output = FileOutputStream::new("/dev/full").unwrap();
        output.write(1).unwrap();
        assert!(failsWith::<IOException>(output.flush()));
    }
    {
        let output = FileOutputStream::new("/dev/full").unwrap();
        output.write_bytes(&bytes, 0, 2).unwrap();
        assert!(failsWith::<IOException>(output.close()));
    }
    {
        // Dropping it tells nothing
        let output = FileOutputStream::new("/dev/full").unwrap();
        output.write(1).unwrap();
    }
    {
        let file = std::fs::OpenOptions::new().write(true).open("/dev/full").unwrap();
        let output = FileOutputStream::new_FILE(Some(file));
        assert!(failsWith::<IOException>(output.write(1)));
        assert!(failsWith::<IOException>(output.write_bytes(&bytes, 0, 2)));
    }
}

#[test]
fn aFileThatCanNotBeOpenedThrows() {
    assert!(failsWith::<FileNotFoundException>(FileInputStream::new(
        "/nonexistent/vitral/file"
    )));
    assert!(failsWith::<FileNotFoundException>(FileOutputStream::new(
        "/nonexistent/vitral/file"
    )));
    assert!(failsWith::<FileNotFoundException>(FileReader::new(
        "/nonexistent/vitral/file"
    )));
    assert!(failsWith::<FileNotFoundException>(FileInputStream::new("/tmp")));
    assert!(failsWith::<FileNotFoundException>(FileOutputStream::new("/tmp")));
    assert!(failsWith::<FileNotFoundException>(FileInputStream::new("")));
    assert_eq!(
        "/nonexistent/vitral/file (No such file or directory)",
        *FileInputStream::new("/nonexistent/vitral/file")
            .err()
            .unwrap()
            .getMessage()
    );
    assert_eq!(
        "/tmp (Is a directory)",
        *FileInputStream::new("/tmp").err().unwrap().getMessage()
    );
}

#[test]
fn closedStreamsThrow() {
    // Arrange
    let temporary = TemporaryFile::new();
    let bytes = [1, 2];
    let output = FileOutputStream::new(temporary.name()).unwrap();
    assert!(output.getFD().valid());
    output.write_bytes(&bytes, 0, 2).unwrap();
    output.write_bytes(&bytes, 0, 0).unwrap();
    output.close().unwrap();

    // Act / Assert
    assert!(!output.getFD().valid());
    assert!(failsWith::<IOException>(output.write(3)));
    assert!(failsWith::<IOException>(output.write_bytes(&bytes, 0, 2)));
    output.write_bytes(&bytes, 0, 0).unwrap();
    output.flush().unwrap();
    output.close().unwrap();

    let input = FileInputStream::new(temporary.name()).unwrap();
    assert!(input.getFD().valid());
    input.close().unwrap();
    let mut buffer = [0; 2];
    assert!(!input.getFD().valid());
    assert!(failsWith::<IOException>(input.read()));
    assert!(failsWith::<IOException>(input.read_bytes(&mut buffer, 0, 2)));
    assert!(failsWith::<IndexOutOfBoundsException>(input.read_bytes(
        &mut buffer,
        -1,
        2
    )));
    assert!(failsWith::<IOException>(input.skip(1)));
    assert!(failsWith::<IOException>(input.available()));
    assert!(!FileInputStream::new_FILE(None).getFD().valid());

    // Assert
    assert_eq!(2, FileInputStream::new(temporary.name()).unwrap().available().unwrap());
}

#[test]
fn channelGivesThePosition() {
    // Arrange
    let temporary = TemporaryFile::new();
    temporary.write(&[10, 20, 30]);
    let input = FileInputStream::new(temporary.name()).unwrap();

    // Act
    input.getChannel().position_long(2).unwrap();

    // Assert
    assert_eq!(2, input.getChannel().position().unwrap());
    assert_eq!(3, input.getChannel().size().unwrap());
    assert_eq!(30, input.read().unwrap());
    assert!(failsWith::<IllegalArgumentException>(
        input.getChannel().position_long(-1)
    ));

    // Act
    input.close().unwrap();

    // Assert
    assert!(!input.getChannel().isOpen());
    assert!(failsWith::<ClosedChannelException>(input.getChannel().position()));
    assert!(failsWith::<ClosedChannelException>(input.getChannel().size()));
    assert!(failsWith::<ClosedChannelException>(
        input.getChannel().position_long(-1)
    ));
}

/// The position counts the bytes that are in the buffer, and changing it writes them.
#[test]
fn channelOfAnOutput() {
    // Arrange
    let temporary = TemporaryFile::new();
    let output = FileOutputStream::new(temporary.name()).unwrap();
    let block: Vec<u8> = (0..10000).map(|i| (i % 251) as u8).collect();

    // Act
    output.write(1).unwrap();
    output.write_bytes(&block, 0, 10000).unwrap();
    output.write_bytes(&block, 0, 100).unwrap();
    let position = output.getChannel().position().unwrap();
    let size = output.getChannel().size().unwrap();
    output.getChannel().position_long(2).unwrap();
    output.write(255).unwrap();
    drop(output);

    // Assert
    let mut expected = vec![1];
    expected.extend_from_slice(&block);
    expected.extend_from_slice(&block[..100]);
    expected[2] = 255;
    assert_eq!(10101, position);
    assert_eq!(10101, size);
    assert_eq!(expected, std::fs::read(temporary.name()).unwrap());
}

#[test]
fn readerOfAPath() {
    // Arrange
    let temporary = TemporaryFile::new();
    temporary.write(b"ab");
    let mut reader = FileReader::new(temporary.name()).unwrap();
    let mut other = FileReader::new_File(&File::new(temporary.name())).unwrap();
    let mut buffer = [0; 4];

    // Act / Assert
    assert_eq!(i32::from(b'a'), reader.read().unwrap());
    assert_eq!(i32::from(b'b'), reader.read().unwrap());
    assert_eq!(-1, reader.read().unwrap());
    reader.close().unwrap();
    assert_eq!(2, other.read_chars(&mut buffer, 1, 3).unwrap());
    assert_eq!(b"\0ab\0", &buffer);
}

/// The stream of the caller stays open after one that has a reference to it.
#[test]
fn streamsCanBeShared() -> Result<(), Exception> {
    // Arrange
    let temporary = TemporaryFile::new();
    temporary.write(b"abc");
    let input = FileInputStream::new(temporary.name())?;
    let mut other = &input;

    // Act
    let first = InputStream::read(&mut other)?;
    let second = input.read()?;

    // Assert
    assert_eq!(i32::from(b'a'), first);
    assert_eq!(i32::from(b'b'), second);
    Ok(())
}

#[test]
fn listFilesGivesTheElementsOfADirectory() {
    // Arrange
    let temporary = TemporaryFile::new();
    std::fs::remove_file(temporary.name()).unwrap();
    let directory = temporary.name().to_string();
    assert!(File::new(&directory).mkdirs());
    assert!(File::new(directory.clone() + "/sub").mkdirs());
    std::fs::write(directory.clone() + "/file", []).unwrap();

    for name in [directory.clone(), directory.clone() + "/"] {
        // Act
        let children = File::new(name).listFiles();

        // Assert
        let mut directories = 0;
        let mut files = 0;
        assert_eq!(2, children.size());
        for child in &children {
            let path = child.getPath();
            directories += i32::from(child.isDirectory() && path == (directory.clone() + "/sub").as_str());
            files += i32::from(child.isFile() && path == (directory.clone() + "/file").as_str());
        }
        assert_eq!(1, directories);
        assert_eq!(1, files);
    }
    std::fs::remove_file(directory.clone() + "/file").unwrap();
    std::fs::remove_dir(directory + "/sub").unwrap();
}

/// As in Java, the file of an empty path does not exist.
#[test]
fn fileOfAnEmptyPath() {
    // Arrange
    let empty = File::new("");
    let relative = File::new("some/name");
    let absolute = File::new("/some/name");

    // Act
    let current = empty.getAbsolutePath();

    // Assert
    assert!(!empty.exists());
    assert!(!empty.isDirectory());
    assert!(!empty.isFile());
    assert!(!empty.canRead());
    assert!(!empty.canWrite());
    assert!(!empty.mkdirs());
    assert_eq!(0, empty.list().size());
    assert_eq!(0, absolute.list().size());
    assert_eq!(b'/', current.charAt(0));
    assert_eq!(current + "/some/name", relative.getAbsolutePath());
    assert_eq!("/some/name", absolute.getAbsolutePath());
    // Unlike Java, which gives false when nothing was created
    assert!(File::new("/").mkdirs());
}

#[test]
fn namesOfFiles() {
    assert_eq!("name", File::new("some/long/name").getName());
    assert_eq!("name", File::new("name").getName());
    // The path has no repeated separators nor one at its end
    for (text, path, name) in [
        ("a/b/", "a/b", "b"),
        ("a//b", "a/b", "b"),
        ("/", "/", ""),
        ("//", "/", ""),
        ("a/", "a", "a"),
        ("", "", ""),
        ("/x/y/z", "/x/y/z", "z"),
        ("x", "x", "x"),
        ("/x", "/x", "x"),
    ] {
        let file = File::new(text);
        assert_eq!(path, file.getPath(), "{text}");
        assert_eq!(name, file.getName(), "{text}");
    }
}

/// Name of the variable that makes `childProgram` do its checks.
const TASK: &str = "VITRAL_TEST_CHILD";

/// It is not a test, but the program that the next one runs, as the current folder is
/// the one of the whole process.
#[test]
fn childProgram() {
    let Ok(folder) = std::env::var(TASK) else {
        return;
    };
    std::env::set_current_dir("/").unwrap();
    assert_eq!("/a/b", File::new("a/b").getAbsolutePath());

    std::fs::create_dir(&folder).unwrap();
    std::env::set_current_dir(&folder).unwrap();
    std::fs::remove_dir(&folder).unwrap();
    // Rust port: as in C++, there is no path to give
    assert_eq!("a/b", File::new("a/b").getAbsolutePath());
}

#[test]
fn absolutePathInTheRootOrADeletedFolder() {
    let folder = std::env::temp_dir().join(format!("vitral-FileStreamsTest-{}", std::process::id()));
    let output = std::process::Command::new(std::env::current_exe().unwrap())
        .args(["java::io::FileStreamsTest::childProgram", "--exact"])
        .env(TASK, folder)
        .output()
        .unwrap();
    assert!(output.status.success(), "{}", String::from_utf8_lossy(&output.stdout));
}

/// The files of `/proc` have the size 0 for Java, although they have bytes.
#[test]
fn sizeOfAFileThatTheSystemMakes() {
    let Ok(input) = FileInputStream::new("/proc/self/status") else {
        return;
    };
    assert_eq!(0, input.getChannel().size().unwrap());
    assert_eq!(0, input.available().unwrap());
    assert_eq!(i32::from(b'N'), input.read().unwrap());
}

/// The same answers as the command `test`, which uses `access`.
#[test]
fn permissionsAreTheOnesOfTheSystem() {
    use std::os::unix::fs::PermissionsExt;

    // Arrange
    let temporary = TemporaryFile::new();
    let directory = TemporaryFile::new();
    std::fs::remove_file(directory.name()).unwrap();
    std::fs::create_dir(directory.name()).unwrap();
    let mut names = vec!["/", "/tmp", "/root", "/etc/passwd", "/etc/shadow", "/dev/null", "/none"];
    names.extend([temporary.name(), directory.name()]);

    for mode in [0o000, 0o200, 0o400, 0o600] {
        for name in [temporary.name(), directory.name()] {
            std::fs::set_permissions(name, std::fs::Permissions::from_mode(mode)).unwrap();
        }
        for name in &names {
            let has = |option: &str| {
                std::process::Command::new("test")
                    .args([option, name])
                    .status()
                    .unwrap()
                    .success()
            };

            // Act / Assert
            assert_eq!(has("-r"), File::new(name).canRead(), "read {name} {mode:o}");
            assert_eq!(has("-w"), File::new(name).canWrite(), "write {name} {mode:o}");
        }
    }
}

#[test]
fn inputAsAnInputStream() {
    // Arrange
    let temporary = TemporaryFile::new();
    temporary.write(b"abcd");
    let mut file = FileInputStream::new(temporary.name()).unwrap();
    let input: &mut dyn InputStream = &mut file;
    let mut buffer = [0; 3];

    // Act / Assert
    assert_eq!(4, input.available().unwrap());
    assert_eq!(1, input.skip(1).unwrap());
    assert_eq!(2, input.read_bytes(&mut buffer, 1, 2).unwrap());
    assert_eq!(b"\0bc", &buffer);
    input.close().unwrap();
    assert!(failsWith::<IOException>(input.available()));
    assert!(failsWith::<IOException>(input.skip(1)));
}
