use std::rc::Rc;

use vitral_base::java::lang::{Double, Object, String};
use vitral_base::java::util::Objects;

struct Point {
    x: i32,
}

impl Object for Point {
    fn equals(&self, other: &Self) -> bool {
        self.x == other.x
    }
}

#[test]
fn EqualsUsesEqualsMethodOrIdentity() {
    // Arrange
    let value = Rc::new(1);
    let other = Rc::new(1);

    // Act / Assert
    assert!(Objects::equals(&String::from("a"), &String::from("a")));
    assert!(!Objects::equals(&String::from("a"), &String::from("b")));
    assert!(Objects::equals(&Point { x: 3 }, &Point { x: 3 }));
    assert!(Objects::equals(&4, &4));
    assert!(Objects::equals(&value, &value.clone()));
    assert!(!Objects::equals(&value, &other));
}

#[test]
fn HashCodeIsTheOneOfJava() {
    // Act / Assert: values of a JVM (JDK 17)
    let hashOf = |text: &str| Objects::hashCode(&String::from(text));
    assert_eq!(0, hashOf(""));
    assert_eq!(99162322, hashOf("hello"));
    assert_eq!(-2082818701, hashOf("the quick brown fox jumps over the lazy dog"));
    assert_eq!(8364, hashOf("\u{20AC}")); // Euro sign
    assert_eq!(1772899, hashOf("\u{1F600}")); // Two UTF-16 units
    assert_eq!(-7, Objects::hashCode(&-7));
    assert_eq!(0, Objects::hashCode(&-1_i64));
    assert_eq!(-2045923535, Objects::hashCode(&123456789012345_i64));
    assert_eq!(-1074266112, Objects::hashCode(&-1.5));
    assert_eq!(1065353216, Objects::hashCode(&1.0_f32));
    assert_eq!(2146959360, Objects::hashCode(&Double::NaN));
    assert_eq!(1231, Objects::hashCode(&true));
}

#[test]
fn DoublesAreEqualAsBoxedOnes() {
    // Act / Assert
    assert!(Objects::equals(&Double::NaN, &Double::NaN));
    assert!(!Objects::equals(&0.0, &-0.0));
    assert!(Objects::equals(&1.5, &1.5));
}
