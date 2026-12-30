use std::sync::atomic::{AtomicU32, Ordering};

use vitral_base::java::io::{File, FileOutputStream};
use vitral_base::java::lang::String;
use vitral_base::java::nio::file::{Files, Path, StandardCopyOption};

// The expected values are the ones of the JDK 17 in Linux.

/// A new directory; each test deletes the files that it leaves in it.
fn newDirectory() -> String {
    static COUNT: AtomicU32 = AtomicU32::new(0);
    let count = COUNT.fetch_add(1, Ordering::Relaxed);
    let path = std::env::temp_dir().join(format!("vitralFiles{}_{count}", std::process::id()));
    let name = String::from(path.to_str().unwrap());
    assert!(File::new(&name).mkdirs());
    name
}

fn touch(name: &String) {
    let os = FileOutputStream::new(name).unwrap();
    assert!(os.getFD().valid());
}

fn deleteIfExists(name: impl AsRef<[u8]>) -> bool {
    Files::deleteIfExists(&File::new(name).toPath()).unwrap()
}

fn canNotBeDeleted(name: impl AsRef<[u8]>) -> bool {
    Files::deleteIfExists(&File::new(name).toPath()).is_err()
}

#[test]
fn pathNames() {
    for (name, expected) in [
        ("", ""),
        ("/", "/"),
        ("//", "/"),
        ("a", "a"),
        ("a/", "a"),
        ("a//b", "a/b"),
        ("/a//b///", "/a/b"),
        ("./a", "./a"),
        ("a/../b", "a/../b"),
    ] {
        assert_eq!(expected, Path::of(name).toString());
        assert_eq!(expected, File::new(name).toPath().toString());
    }
}

#[test]
fn deletingFiles() {
    // Arrange
    let dir = newDirectory();
    let file = &dir + "/f";

    // Act / Assert
    assert!(!deleteIfExists(&dir + "/none"));
    touch(&file);
    assert!(deleteIfExists(&file));
    assert!(!File::new(&file).exists());
    assert!(!deleteIfExists(&file));
    touch(&file);
    assert!(deleteIfExists(&file + "/"));
    touch(&file);
    assert!(canNotBeDeleted(&file + "/x"));
    assert!(canNotBeDeleted(&dir));
    assert!(canNotBeDeleted(""));
    assert!(deleteIfExists(&file));
    assert!(deleteIfExists(&dir));
    assert!(!File::new(&dir).exists());
}

/// The link is deleted, and not the directory or the file.
#[test]
fn deletingLinks() {
    // Arrange
    let dir = newDirectory();
    let link = &dir + "/link";
    std::os::unix::fs::symlink(&*dir._asStr(), &*link._asStr()).unwrap();

    // Act / Assert
    assert!(deleteIfExists(&link));
    assert!(File::new(&dir).exists());
    assert!(deleteIfExists(&dir));
}

#[test]
fn renameTo() {
    // Arrange
    let dir = newDirectory();
    let f = File::new(&dir + "/f");
    let g = File::new(&dir + "/g");

    // Act / Assert
    assert!(!f.renameTo(&g));
    touch(&f.getPath());
    assert!(f.renameTo(&g));
    assert!(!f.exists());
    assert!(g.exists());
    touch(&f.getPath());
    assert!(g.renameTo(&f));
    assert!(!g.exists());
    assert!(f.renameTo(&f));
    assert!(File::new(&dir + "/f/").renameTo(&g));
    assert!(!g.renameTo(&File::new(&dir)));
    assert!(!g.renameTo(&File::new("")));
    assert!(!File::new("").renameTo(&f));
    assert!(!g.renameTo(&File::new(&dir + "/none/g")));
    assert!(deleteIfExists(g.getPath()));
    assert!(deleteIfExists(&dir));
}

#[test]
fn readString() {
    // Arrange
    let dir = newDirectory();
    let name = &dir + "/f";

    // Act / Assert
    assert!(Files::readString(&Path::of(&name)).is_err());
    assert!(Files::readString(&Path::of(&dir)).is_err());
    assert!(Files::readString(&Path::of("")).is_err());
    touch(&name);
    assert_eq!("", Files::readString(&Path::of(&name)).unwrap());

    // Act
    {
        let os = FileOutputStream::new(&name).unwrap();
        for i in 0..5000 {
            os.write(i32::from(b'a') + i % 26).unwrap();
        }
        os.close().unwrap();
    }
    let text = Files::readString(&Path::of(&name)).unwrap();

    // Assert
    assert_eq!(5000, text.length());
    assert_eq!(b'a' + (4999 % 26) as u8, text.charAt(4999));
    assert!(deleteIfExists(&name));
    assert!(deleteIfExists(&dir));
}

#[test]
fn writeAndReadAllBytes() {
    // Arrange
    let dir = newDirectory();
    let path = Path::of(&dir + "/f");
    let written: Vec<u8> = (0..6000).map(|i| (i % 251) as u8).collect();

    // Act
    let result = Files::write(&path, &written).unwrap();

    // Assert
    assert_eq!(path.toString(), result.toString());
    assert_eq!(written, Files::readAllBytes(&path).unwrap());

    // Act
    // The old content is lost
    Files::write(&path, &[]).unwrap();

    // Assert
    assert!(Files::readAllBytes(&path).unwrap().is_empty());
    assert!(Files::readAllBytes(&Path::of(&dir + "/none")).is_err());
    assert!(Files::readAllBytes(&Path::of("")).is_err());
    assert!(Files::write(&Path::of(&dir), &[1]).is_err());
    assert!(Files::write(&Path::of(&dir + "/none/f"), &[1]).is_err());
    assert!(deleteIfExists(&dir + "/f"));
    assert!(deleteIfExists(&dir));
}

#[test]
fn copy() {
    // Arrange
    let dir = newDirectory();
    let source = Path::of(&dir + "/source");
    let target = Path::of(&dir + "/target");
    let missing = Path::of(&dir + "/none");
    let replace = StandardCopyOption::REPLACE_EXISTING;
    Files::write(&source, b"one").unwrap();

    // Act
    let result = Files::copy(&source, &target).unwrap();

    // Assert
    assert_eq!(target.toString(), result.toString());
    assert_eq!("one", Files::readString(&target).unwrap());

    // Act / Assert
    Files::write(&source, b"two!").unwrap();
    assert!(Files::copy(&source, &target).is_err());
    assert!(Files::copy(&missing, &target).is_err());
    assert!(Files::copy(&Path::of(&dir), &missing).is_err());
    assert!(Files::copy(&source, &Path::of(&dir + "/none/f")).is_err());
    assert_eq!("one", Files::readString(&target).unwrap());

    // Act
    Files::copy_StandardCopyOption(&source, &target, replace).unwrap();
    Files::copy_StandardCopyOption(&source, &source, replace).unwrap();

    // Assert
    assert_eq!("two!", Files::readString(&target).unwrap());
    assert_eq!("two!", Files::readString(&source).unwrap());

    // Act / Assert
    // The target is kept if there is nothing to copy
    assert!(Files::copy_StandardCopyOption(&missing, &target, replace).is_err());
    assert_eq!("two!", Files::readString(&target).unwrap());
    assert!(deleteIfExists(target.toString()));
    assert!(deleteIfExists(source.toString()));
    assert!(deleteIfExists(&dir));
}

/// A copy that fails does not leave a part of the target.
#[test]
fn failedCopyLeavesNothing() {
    // Arrange: this file can be opened, but not read
    let dir = newDirectory();
    let source = Path::of("/proc/self/mem");
    let target = Path::of(&dir + "/target");
    if !File::new("/proc/self/mem").canRead() {
        eprintln!("/proc/self/mem is not available");
        return;
    }

    // Act / Assert
    assert!(Files::copy(&source, &target).is_err());
    assert!(!File::new(target.toString()).exists());
    assert!(deleteIfExists(&dir));
}
