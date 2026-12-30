use vitral_base::java::lang::StringBuilder;
use vitral_base::java::text::{DecimalFormat, FieldPosition, SimpleDateFormat};
use vitral_base::java::util::Date;

// The expected values are the ones that JDK 17 gives

fn decimal(pattern: &str, value: f64) -> String {
    DecimalFormat::new_String(pattern).unwrap().format(value).to_string()
}

#[test]
fn given_patterns_when_formatting_then_asInJava() {
    assert_eq!("0.12", decimal("0.00", 0.125));
    assert_eq!("0.38", decimal("0.00", 0.375));
    assert_eq!("-0.00", decimal("0.00", -0.001));
    assert_eq!("0.1", decimal("0.0", 0.15));
    assert_eq!("1,234,567.89", decimal("#,##0.00", 1234567.891));
    assert_eq!("99,999,999,999,999,990,000,000", decimal("#,##0", 1e23));
    assert_eq!("01.5", decimal("00.0", 1.5));
    assert_eq!(".5", decimal(".##", 0.5));
    assert_eq!("2.", decimal("0.", 2.5));
    assert_eq!(".0000001", decimal("", 1e-7));
    assert_eq!("1,2,3,4,5,6,7.9", decimal("##,#0,0.0", 1234567.891));
    assert_eq!("NaN", decimal("0", f64::NAN));
    assert_eq!("-\u{221E}", decimal("0", f64::NEG_INFINITY));
    let whole = DecimalFormat::new_String("#,##0.0").unwrap();
    assert_eq!("-1,234,567,890,123.0", whole.format(-1234567890123i64).to_string());
    assert_eq!("0.333", DecimalFormat::new().format(1.0 / 3.0).to_string());
}

#[test]
fn given_badPatterns_when_constructing_then_illegalArgumentException() {
    for pattern in ["#,", "0#", "0.#0", "#0#", "0,", "0.0.0", "0%"] {
        assert!(DecimalFormat::new_String(pattern).is_err(), "{pattern}");
    }
}

#[test]
fn given_aField_when_formatting_then_itsPlace() {
    let format = DecimalFormat::new_String("#,##0.0#").unwrap();
    let mut out = StringBuilder::new_String("xy");
    let mut integer = FieldPosition::new(DecimalFormat::INTEGER_FIELD);
    let mut fraction = FieldPosition::new(DecimalFormat::FRACTION_FIELD);
    format
        .format_StringBuffer_FieldPosition(-1234.5, &mut out, &mut integer)
        .unwrap();
    assert_eq!("xy-1,234.5", out.toString().to_string());
    assert_eq!(3, integer.getBeginIndex());
    assert_eq!(8, integer.getEndIndex());
    let mut out2 = StringBuilder::new_String("xy");
    format
        .format_StringBuffer_FieldPosition(0.25, &mut out2, &mut fraction)
        .unwrap();
    assert_eq!(4, fraction.getBeginIndex());
    assert_eq!(6, fraction.getEndIndex());
}

// The local time of these tests is UTC: `.cargo/config.toml` sets the variable `TZ`.

fn write(pattern: &str) -> String {
    let date = Date::new_long(1234567890123);
    SimpleDateFormat::new(pattern).unwrap().format(&date).to_string()
}

fn read(pattern: &str, text: &str) -> i64 {
    SimpleDateFormat::new(pattern).unwrap().parse(text).unwrap().getTime()
}

/// The place of the error.
fn errorOf(pattern: &str, text: &str) -> i32 {
    let problem = SimpleDateFormat::new(pattern).unwrap().parse(text).unwrap_err();
    problem.getErrorOffset()
}

#[test]
fn given_patternsOfDates_when_formatting_then_asInJava() {
    assert_eq!("2009-02-13T23:31:30.123", write("yyyy-MM-dd'T'HH:mm:ss.SSS"));
    assert_eq!("09 2009 02009", write("yy y yyyyy"));
    assert_eq!("2 Feb February", write("M MMM MMMM"));
    assert_eq!("013 123 0123", write("ddd S SSSS"));
    assert_eq!("'09' o'clock", write("''yy'' 'o''clock'"));
    assert!(SimpleDateFormat::new("'a").is_err());
    assert!(SimpleDateFormat::new("x").is_err());
}

#[test]
fn given_texts_when_parsing_then_asInJava() {
    assert_eq!(1234483200000, read("yyyy-MM-dd", " 2009-02-13"));
    assert_eq!(1233619200000, read("yyyy-MM-dd", "2009-2-3xx"));
    assert_eq!(1267920000000, read("yyyy-MM-dd", "2009-14-35"));
    assert_eq!(1234483200000, read("yyyyMMdd", "20090213"));
    assert_eq!(1230768000000, read("yy", "09"));
    assert_eq!(915148800000, read("yy", "99"));
    assert_eq!(3723004, read("HH:mm:ss.SSS", "01:02:03.4"));
    assert_eq!(1233446400000, read("yyyy MMM", "2009 FEBRUARY"));
    assert_eq!(7, errorOf("yyyy-MM-dd", "2009-02"));
    assert_eq!(0, errorOf("yyyy-MM-dd", "x"));
}

/// The blanks before a number take places of its field.
#[test]
fn given_fieldsWithoutSeparators_when_parsing_then_asInJava() {
    assert_eq!(664848000000, read("yyMMdd", "91 1026"));
    assert_eq!(-55828477334000, read("yyyyMMddHHmmss", "201-11224025746"));
    assert_eq!(1234483200000, read("yyyyMMdd", "2009 213"));
    assert_eq!(1234483200000, read("yyyyMMMdd", "2009Feb13"));
    assert_eq!(1223856000000, read("yyyyMMdd", "2009-213"));
    assert_eq!(3720000, read("HHmm", "1 2 3"));
    assert_eq!(2, errorOf("dMMM", "4 Feb"));
    assert_eq!(3, errorOf("d MMM", "4  Feb"));
    assert_eq!(4, errorOf("yyyyMM", "2009 "));
    assert_eq!(6, errorOf("yyyyMMdd", "200902"));
}
