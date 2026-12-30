use vitral_base::java::lang::String;
use vitral_base::java::util::Base64;

fn encode(text: &str) -> String {
    Base64::getEncoder().encodeToString(text.as_bytes())
}

/// The examples of RFC 4648.
#[test]
fn given_theTextsOfTheRfc_when_encoded_then_theyHaveTheirPadding() {
    assert_eq!("", encode(""));
    assert_eq!("Zg==", encode("f"));
    assert_eq!("Zm8=", encode("fo"));
    assert_eq!("Zm9v", encode("foo"));
    assert_eq!("Zm9vYmFy", encode("foobar"));
}

#[test]
fn given_allTheBytes_when_encodedAndDecoded_then_theyAreTheSame() {
    // Arrange
    let bytes: Vec<u8> = (0..=255).collect();

    // Act
    let decoded = Base64::getDecoder()
        .decode(Base64::getEncoder().encodeToString(&bytes))
        .unwrap();

    // Assert
    assert_eq!(bytes, decoded._asSlice());
}

#[test]
fn given_wrongTexts_when_decoded_then_anExceptionIsThrown() {
    for text in ["Zg=", "Z", "Zm9*", "Zg==Zg=="] {
        assert!(Base64::getDecoder().decode(text).is_err(), "{text}");
    }
}

#[test]
fn given_aTextWithoutPadding_when_decoded_then_itIsTheSame() {
    assert_eq!(b"fo", Base64::getDecoder().decode("Zm8").unwrap()._asSlice());
}
