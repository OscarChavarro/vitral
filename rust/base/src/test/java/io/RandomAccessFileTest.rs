use vitral_base::java::io::{File, FileNotFoundException, IOException, RandomAccessFile};
use vitral_base::java::lang::{IllegalArgumentException, IndexOutOfBoundsException, ThrowableType};

use super::TemporaryFile::TemporaryFile;

/// The class of the exception of a failed operation.
fn failsWith<T: ThrowableType>(result: Result<impl Sized, impl ThrowableType>) -> bool {
    result.err().is_some_and(|exception| exception.isInstanceOf::<T>())
}

#[test]
fn missingFileInReadMode() {
    for (name, mode) in [
        ("/nonexistent/vitral/file", "r"),
        ("/nonexistent/vitral/file", "rw"),
        ("/tmp", "r"),
        ("", "r"),
    ] {
        assert!(failsWith::<FileNotFoundException>(RandomAccessFile::new(name, mode)));
    }
}

#[test]
fn unknownMode() {
    let exception = RandomAccessFile::new("/nonexistent/vitral/file", "w").err().unwrap();

    assert!(exception.isInstanceOf::<IllegalArgumentException>());
    assert_eq!(
        "Illegal mode \"w\" must be one of \"r\" or \"rw\"",
        *exception.getMessage()
    );
}

#[test]
fn readAtAnyPosition() {
    // Arrange
    let file = TemporaryFile::new();
    let mut id = [0; 4];
    file.write(&[b'P', b'W', b'A', b'D', 2, 0, 0, 0, 16, 0, 0, 0]);

    // Act
    let f = RandomAccessFile::new(file.name(), "r").unwrap();

    // Assert
    assert!(f.getFD().valid());
    assert_eq!(12, f.length().unwrap());

    // Act / Assert
    f.seek(8).unwrap();
    assert_eq!(16, f.read().unwrap());
    assert_eq!(3, f.skipBytes(5).unwrap());
    assert_eq!(12, f.getFilePointer().unwrap());
    assert_eq!(-1, f.read().unwrap());

    // Act / Assert
    f.seek(0).unwrap();
    assert_eq!(4, f.read_bytes(&mut id, 0, 4).unwrap());
    assert_eq!(b'P', id[0]);
    assert_eq!(b'D', id[3]);
    assert_eq!(4, f.getChannel().position().unwrap());

    // Act / Assert
    f.getChannel().position_long(1).unwrap();
    assert_eq!(i32::from(b'W'), f.read().unwrap());
    assert!(failsWith::<IOException>(f.write(1)));
    assert!(failsWith::<IOException>(f.seek(-1)));

    // Act
    f.close().unwrap();

    // Assert
    assert!(!f.getFD().valid());
    assert!(failsWith::<IOException>(f.getFilePointer()));
}

#[test]
fn readWriteMode() {
    // Arrange
    let file = TemporaryFile::new();
    let first = [4, 3, 2, 1, 0xfb, 0xff, 0xff, 0xff];

    // Act / Assert
    {
        let f = RandomAccessFile::new(file.name(), "rw").unwrap();
        assert!(f.getFD().valid());
        f.write_bytes(&first, 0, 8).unwrap();
        f.seek(0).unwrap();
        assert_eq!(4, f.read().unwrap());
        f.write(9).unwrap(); // write right after a read
        assert_eq!(2, f.getFilePointer().unwrap());
        assert_eq!(8, f.length().unwrap());
    }
    {
        // "rw" does not truncate
        let f = RandomAccessFile::new(file.name(), "rw").unwrap();
        assert_eq!(8, f.length().unwrap());
        assert_eq!(4, f.read().unwrap());
        assert_eq!(9, f.read().unwrap());
        f.seek(4).unwrap();
        assert_eq!(0xfb, f.read().unwrap());
        f.setLength(2).unwrap();
        assert_eq!(2, f.length().unwrap());
        assert_eq!(2, f.getFilePointer().unwrap());
    }
}

#[test]
fn invalidArgumentsAndReadMode() {
    // Arrange
    let temporary = TemporaryFile::new();
    let bytes = [1, 2, 3, 4];
    let mut buffer = [0; 4];
    temporary.write(&bytes);
    let file = RandomAccessFile::new(temporary.name(), "r").unwrap();

    // Act / Assert
    for (offset, length) in [(-1, 1), (0, -1), (3, 2)] {
        assert!(failsWith::<IndexOutOfBoundsException>(file.read_bytes(
            &mut buffer,
            offset,
            length
        )));
    }
    assert_eq!(0, file.read_bytes(&mut buffer, 0, 0).unwrap());
    assert_eq!(0, file.skipBytes(0).unwrap());
    assert_eq!(0, file.skipBytes(-3).unwrap());
    assert!(failsWith::<IOException>(file.write_bytes(&bytes, 0, 1)));
    assert!(failsWith::<IOException>(file.write(1)));
    assert!(failsWith::<IOException>(file.setLength(1)));
    assert_eq!(4, file.length().unwrap());
}

#[test]
fn readWriteModeCreatesTheFile() {
    // Arrange
    let temporary = TemporaryFile::new();
    let bytes = [1, 2, 3, 4];
    std::fs::remove_file(temporary.name()).unwrap();
    let file = RandomAccessFile::new(temporary.name(), "rw").unwrap();

    // Act
    file.write_bytes(&bytes, 1, 3).unwrap();
    file.write_bytes(&bytes, 0, 0).unwrap();

    // Assert
    assert_eq!(3, file.length().unwrap());
    assert!(failsWith::<IndexOutOfBoundsException>(file.write_bytes(&bytes, 4, 1)));
    assert!(failsWith::<IndexOutOfBoundsException>(file.write_bytes(&bytes, -1, 1)));
    assert!(failsWith::<IOException>(file.setLength(-1)));
    file.close().unwrap();
    assert!(File::new(temporary.name()).exists());
}

/// /dev/full does not accept bytes.
#[test]
fn errorsOfTheSystem() {
    // Arrange
    if !File::new("/dev/full").canWrite() {
        eprintln!("/dev/full is not available");
        return;
    }
    let full = RandomAccessFile::new("/dev/full", "rw").unwrap();
    let block = vec![0; 70000];

    // Act / Assert
    assert!(failsWith::<IOException>(full.write_bytes(&block, 0, 70000)));
    assert!(failsWith::<IOException>(full.setLength(10)));
}

/// The file behaves as an array of bytes, with any order of operations.
#[test]
fn operationsInAnyOrder() {
    // Arrange
    let temporary = TemporaryFile::new();
    let file = RandomAccessFile::new(temporary.name(), "rw").unwrap();
    let mut model: Vec<u8> = Vec::new();
    let mut position = 0;
    let mut seed: u32 = 12345;
    let mut next = |bound: usize| {
        seed = seed.wrapping_mul(1103515245).wrapping_add(12345);
        (seed >> 8) as usize % bound
    };

    // Act / Assert
    for _ in 0..5000 {
        match next(6) {
            0 => {
                position = next(model.len() + 100);
                file.seek(position as i64).unwrap();
            }
            1 => {
                let expected = model.get(position).map_or(-1, |&byte| i32::from(byte));
                assert_eq!(expected, file.read().unwrap());
                position += usize::from(expected >= 0);
            }
            2 | 3 => {
                let length = 1 + next(9000);
                let mut buffer = vec![0; length];
                let expected = model.get(position..).unwrap_or(&[]);
                let expected = &expected[..expected.len().min(length)];
                let count = file.read_bytes(&mut buffer, 0, length as i32).unwrap();
                assert_eq!(expected, &buffer[..count.max(0) as usize]);
                position += expected.len();
            }
            4 => {
                let length = if next(2) == 0 { 1 } else { 1 + next(9000) };
                let bytes: Vec<u8> = (0..length).map(|_| next(256) as u8).collect();
                file.write_bytes(&bytes, 0, length as i32).unwrap();
                model.resize(model.len().max(position + length), 0);
                model[position..][..length].copy_from_slice(&bytes);
                position += length;
            }
            _ => {
                let length = next(model.len() + 50);
                file.setLength(length as i64).unwrap();
                model.resize(length, 0);
                position = position.min(length);
            }
        }
        assert_eq!(position as i64, file.getFilePointer().unwrap());
    }
    drop(file);
    assert_eq!(model, std::fs::read(temporary.name()).unwrap());
}
