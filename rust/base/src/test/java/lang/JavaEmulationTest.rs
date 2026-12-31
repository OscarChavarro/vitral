use vitral_base::java::lang::{Boolean, StringBuilder, System};
use vitral_base::java::util::ArrayList;
use vitral_base::java::util::concurrent::ConcurrentLinkedQueue;

#[test]
fn ArrayListAddAllTellsWhetherTheListChanged() {
    // Arrange
    let mut list: ArrayList<i32> = ArrayList::new();
    let empty = ArrayList::new();
    let mut other = ArrayList::new();
    other.add(1);

    // Act
    let emptyAdded = list.addAll(&empty);
    let otherAdded = list.addAll(&other);
    let selfAdded = list.addAll(&list.clone());

    // Assert
    assert!(!emptyAdded);
    assert!(otherAdded);
    assert!(selfAdded);
    assert_eq!(2, list.size());
}

#[test]
fn ConcurrentLinkedQueueAddReturnsTrue() {
    // Arrange
    let queue = ConcurrentLinkedQueue::new();

    // Act
    let added = queue.add(1);

    // Assert
    assert!(added);
}

#[test]
fn SystemSetPropertyReturnsThePreviousValue() {
    // Act
    let beforeFirst = System::setProperty("vitral.test.previous", "a");
    let beforeSecond = System::setProperty("vitral.test.previous", "b");

    // Assert
    assert_eq!("", beforeFirst);
    assert_eq!("a", beforeSecond);
    assert_eq!("b", System::getProperty("vitral.test.previous"));
}

/// The variable is in `.cargo/config.toml`: changing the environment is not safe in
/// a program with threads.
#[test]
fn SystemGetenvReturnsTheValueOfTheVariable() {
    assert_eq!("blue", System::getenv("VITRAL_TEST_GETENV"));
    assert_eq!("", System::getenv("VITRAL_TEST_GETENV_MISSING"));
}

#[test]
fn StringBuilderAppendsAPartOfTheCharacters() {
    let mut sb = StringBuilder::new();

    sb._append_int_int("abcdef", 2, 2);

    assert_eq!("cd", sb.toString());
}

#[test]
fn BooleanGetBooleanReadsAProperty() {
    System::setProperty("vitral.test.flag", "TRUE");
    System::setProperty("vitral.test.noFlag", "yes");

    assert!(Boolean::getBoolean("vitral.test.flag"));
    assert!(!Boolean::getBoolean("vitral.test.noFlag"));
    assert!(!Boolean::getBoolean("vitral.test.missingFlag"));
}
