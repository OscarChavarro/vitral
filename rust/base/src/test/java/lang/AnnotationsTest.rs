use vitral_base::java::lang::{Deprecated, FunctionalInterface, Override, String, SuppressWarnings};
use vitral_base::java::util::ArrayList;

#[test]
fn given_theirValues_when_getting_then_theyAreTheSame() {
    let mut names = ArrayList::new();
    names.add(String::from("unused"));
    assert_eq!("unused", SuppressWarnings::new(names).getValue()[0]);
    assert_eq!("9", *Deprecated::new("9", true).getSince());
    assert!(!Deprecated::default().isForRemoval());
    let _ = Override;
    let _ = FunctionalInterface;
}
