use vitral_base::java::security::SecureRandom;

#[test]
fn given_twoArrays_when_filling_then_theyAreDifferent() {
    let mut random = SecureRandom::new();
    let mut first = [0; 32];
    let mut second = [0; 32];
    random.nextBytes(&mut first).unwrap();
    random.nextBytes(&mut second).unwrap();
    random.nextBytes(&mut []).unwrap();
    assert_ne!([0; 32], first);
    assert_ne!(first, second);
}
