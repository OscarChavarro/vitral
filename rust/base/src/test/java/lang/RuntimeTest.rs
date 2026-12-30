use vitral_base::java::lang::Runtime;

#[test]
fn ThereIsAProcessorAndOneRuntime() {
    assert!(Runtime::getRuntime().availableProcessors() >= 1);
    assert!(std::ptr::eq(Runtime::getRuntime(), Runtime::getRuntime()));
}
