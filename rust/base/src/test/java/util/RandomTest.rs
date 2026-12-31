use vitral_base::java::util::Random;

// The expected values are the ones that JDK 17 gives

#[test]
fn given_aSeed_when_askingForValues_then_theyAreTheOnesOfJava() {
    let mut random = Random::new_long(42);

    assert_eq!(-1170105035, random.nextInt());
    assert_eq!(3, random.nextInt_int(10));
    assert_eq!(10, random.nextInt_int(16));
    assert_eq!(51474442, random.nextInt_int(1 << 30));
    assert_eq!(662969970, random.nextInt_int((1 << 30) + 1));
    assert_eq!(0.9420735430282128, random.nextDouble());
    assert!(random.nextBoolean());
    assert_eq!(0.2809776380727795, random.nextGaussian());
    assert_eq!(0.6846227956326554, random.nextGaussian());

    random.nextGaussian();
    random.setSeed(-7);
    assert_eq!(1155869324, random.nextInt());
    assert_eq!(0.9014975826916275, random.nextDouble());
    assert_eq!(-0.6133461832585689, random.nextGaussian());
}

#[test]
#[should_panic(expected = "bound must be positive")]
fn given_aBoundThatIsNotPositive_when_askingForAValue_then_itPanics() {
    Random::new().nextInt_int(0);
}

/// Half of the values of the generator do not fill a group of this limit, and are
/// not used.
#[test]
fn given_aLargeLimit_when_nextInt_then_theSequenceOfJava() {
    let mut random = Random::new_long(3);
    let expected = [
        152454210, 144139128, 488197459, 757666882, 142793614, 64032981, 883832806, 290368137, 327992911, 88791913,
        297019259, 1029052793,
    ];
    for value in expected {
        assert_eq!(value, random.nextInt_int((1 << 30) + 1));
    }
}
