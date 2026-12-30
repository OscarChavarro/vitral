use vitral_base::java::lang::reflect::Method;
use vitral_base::java::lang::{String, StringBuilder};

#[test]
fn given_aFunction_when_invoking_then_itReceivesTheTargetAndTheArguments() {
    let method = Method::new("add", |target: &mut StringBuilder, (text, number): (String, i32)| {
        target.append(text).append(number);
        target.length()
    });
    let mut target = StringBuilder::new();
    assert_eq!("add", *method.getName());
    assert_eq!(3, method.invoke(&mut target, (String::from("ab"), 1)));
    assert_eq!("ab1", target.toString());
}
