use vitral_base::java::lang::{Object, StackTraceElement};

// The expected values are the ones that JDK 17 gives

#[test]
fn given_places_when_toString_then_asInJava() {
    let text = |fileName, line| StackTraceElement::new("a.B", "m", fileName, line).toString();
    assert_eq!("a.B.m(F.java:7)", text(Some("F.java"), 7));
    assert_eq!("a.B.m(F.java:0)", text(Some("F.java"), 0));
    assert_eq!("a.B.m(F.java)", text(Some("F.java"), -1));
    assert_eq!("a.B.m(Unknown Source)", text(None, 7));
    assert_eq!("a.B.m(Native Method)", text(Some("F.java"), -2));
}

#[test]
fn given_places_when_hashCodeAndEquals_then_asInJava() {
    let known = StackTraceElement::new("a.B", "m", Some("F.java"), 7);
    let unknown = StackTraceElement::new("a.B", "m", None, 7);
    assert_eq!(20339813, known.hashCode());
    assert_eq!(901751279, unknown.hashCode());
    assert!(known.equals(&StackTraceElement::new("a.B", "m", Some("F.java"), 7)));
    assert!(!known.equals(&unknown));
    assert!(unknown.getFileName().is_none());
}

#[test]
fn given_aPlace_when_itsPartsAreAsked_then_theyAreTheGivenOnes() {
    let place = StackTraceElement::new("a.B", "m", Some("F.java"), 7);

    assert_eq!("a.B", *place.getClassName());
    assert_eq!("m", *place.getMethodName());
    assert_eq!("F.java", *place.getFileName().unwrap());
    assert_eq!(7, place.getLineNumber());
}
