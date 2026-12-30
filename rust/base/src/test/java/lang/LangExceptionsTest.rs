use vitral_base::java::lang::{
    ArithmeticException, CloneNotSupportedException, Exception, IndexOutOfBoundsException, NegativeArraySizeException,
    RuntimeException, StringIndexOutOfBoundsException, ThrowableType,
};

#[test]
fn given_theirParents_when_catching_then_asInJava() {
    assert!(ArithmeticException::new("/ by zero").isInstanceOf::<RuntimeException>());
    assert!(NegativeArraySizeException::new("-1").isInstanceOf::<RuntimeException>());
    assert!(CloneNotSupportedException::new("X").isInstanceOf::<Exception>());
    assert!(StringIndexOutOfBoundsException::new_int(3).isInstanceOf::<IndexOutOfBoundsException>());
    assert_eq!(
        "String index out of range: 3",
        *StringIndexOutOfBoundsException::new_int(3).getMessage()
    );
}
