use std::process::Command;

use vitral_base::java::lang::{StringBuilder, ThrowableType};
use vitral_base::java::text::{_TimeZone, DecimalFormat, FieldPosition, SimpleDateFormat};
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
    assert_eq!("1.5", decimal("0.0##", 1.4999999));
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

#[test]
fn given_integers_when_formatting_then_asInJava() {
    let format = |pattern: &str, value: i32| DecimalFormat::new_String(pattern).unwrap().format(value).to_string();
    assert_eq!("0", format("#", 0));
    assert_eq!("0", format("#.#", 0));
    assert_eq!("-7", format("#", -7));
    assert_eq!("1,234", format("#,##0", 1234));
    assert_eq!("0", decimal("#", 0.0));
    assert_eq!("1.5", decimal("0.0###", 1.5));
}

#[test]
fn given_aNumberWithoutTheField_when_formatting_then_anEmptyPlace() {
    let format = DecimalFormat::new_String("0").unwrap();
    let mut out = StringBuilder::new_String("xy");
    for field in [DecimalFormat::FRACTION_FIELD, 7] {
        let mut position = FieldPosition::new(field);
        position.setBeginIndex(5);
        format
            .format_StringBuffer_FieldPosition(f64::NAN, &mut out, &mut position)
            .unwrap();
        assert_eq!((0, 0), (position.getBeginIndex(), position.getEndIndex()), "{field}");
    }
    assert_eq!("xyNaNNaN", out.toString().to_string());
}

#[test]
fn given_badPatterns_when_constructing_then_theMessagesOfJava() {
    let problemOf = |pattern: &str| {
        DecimalFormat::new_String(pattern)
            .err()
            .unwrap()
            .getMessage()
            .to_string()
    };
    for pattern in ["#,##0.0,", "0.,0", "0,.0"] {
        assert_eq!(format!("Malformed pattern \"{pattern}\""), problemOf(pattern));
    }
    for pattern in ["0.,.", ".0,."] {
        assert_eq!(
            format!("Multiple decimal separators in pattern \"{pattern}\""),
            problemOf(pattern)
        );
    }
    assert_eq!("Unexpected '0' in pattern \"0.,#0\"", problemOf("0.,#0"));
}

/// The letters of Java that this layer does not have are also an error.
#[test]
fn given_lettersThatAreNotOfAPattern_when_constructing_then_illegalArgumentException() {
    let problemOf = |pattern: &str| SimpleDateFormat::new(pattern).err().unwrap().getMessage().to_string();
    assert_eq!("Illegal pattern character 'b'", problemOf("yyyy b"));
    assert_eq!("Unterminated quote", problemOf("'a"));
    assert_eq!("Unsupported pattern character 'E'", problemOf("E, d"));
}

#[test]
fn given_quotedTexts_when_parsing_then_asInJava() {
    assert_eq!(1234567890000, read("yyyy-MM-dd'T'HH:mm:ss", "2009-02-13T23:31:30"));
    assert_eq!(1230768000000, read("''yyyy' o''clock'", "'2009 o'clock"));
    assert_eq!(4, errorOf("yyyy'T'", "2009x"));
    assert_eq!(0, errorOf("''yyyy", "2009"));
}

/// The fields of Java have 32 bits.
#[test]
fn given_numbersThatAreTooLarge_when_parsing_then_asInJava() {
    let cases = [
        ("2147483648", -2147483648),
        ("99999999999", 1215752191),
        ("-99999999999", -1215752191),
        ("9223372036854775807", -1),
        ("9223372036854775808", 2147483647),
        ("-9223372036854775808", 0),
        ("-9223372036854775809", -2147483648),
        ("99999999999999999999", 2147483647),
        ("-99999999999999999999", -2147483648),
    ];
    for (text, value) in cases {
        assert_eq!(value, read("S", text), "{text}");
        assert_eq!(value * 1000, read("s", text), "{text}");
    }
}

/// The years of two digits are in the hundred years that start 80 years ago, today.
#[test]
fn given_aDateBeforeTheHundredYears_when_parsing_then_theNextCentury() {
    let year = |millis: i64| -> i32 {
        let format = SimpleDateFormat::new("yyyy").unwrap();
        format.format(&Date::new_long(millis)).to_string().parse().unwrap()
    };
    let first = year(Date::new().getTime()) - 80;
    let limits = [
        (format!("{:02}0101", first % 100), first + 100),
        (format!("{:02}1232", first % 100), first + 1),
        (format!("{:02}0101", (first + 1) % 100), first + 1),
        (format!("{:02}0101", (first + 99) % 100), first + 99),
    ];
    for (text, expected) in limits {
        assert_eq!(expected, year(read("yyMMdd", &text)), "{text}");
    }
}

/// Name of the variable with what `childProgram` has to do.
const TASK: &str = "VITRAL_TEST_CHILD";

/// Runs `childProgram` with a value of `TZ`, or without it. The program fails when its
/// checks do.
fn runChild(task: &str, timeZone: Option<&str>) {
    let mut command = Command::new(std::env::current_exe().unwrap());
    command
        .args(["java::text::FormatsTest::childProgram", "--exact"])
        .env(TASK, task)
        .env_remove("TZ");
    if let Some(timeZone) = timeZone {
        command.env("TZ", timeZone);
    }
    let output = command.output().unwrap();
    assert!(output.status.success(), "{}", String::from_utf8_lossy(&output.stdout));
}

/// It is not a test, but the program that the tests of this file run.
#[test]
fn childProgram() {
    match std::env::var(TASK).as_deref() {
        Ok("changes") => {
            // A time that did not exist, and one that happened twice
            let pattern = "yyyy-MM-dd HH:mm";
            assert_eq!(1710055800000, read(pattern, "2024-03-10 02:30"));
            assert_eq!(1730615400000, read(pattern, "2024-11-03 01:30"));
            assert_eq!(1710052200000, read(pattern, "2024-03-10 01:30"));
            let format = SimpleDateFormat::new(pattern).unwrap();
            assert_eq!(
                "2024-03-10 03:30",
                format.format(&Date::new_long(1710055800000)).to_string()
            );
            assert_eq!(
                "2024-11-03 01:30",
                format.format(&Date::new_long(1730611800000)).to_string()
            );
        }
        Ok("system") => {
            let system = _TimeZone::of("/etc/localtime");
            let local = _TimeZone::getDefault();
            for month in 0..24 {
                let instant = 1700000000 + month * 30 * 24 * 3600;
                assert_eq!(system.getOffset(instant), local.getOffset(instant));
            }
        }
        _ => {}
    }
}

/// The instants are the ones of the zone `America/New_York` of JDK 17.
#[test]
fn given_aLocalTimeWhenTheClocksChange_when_parsing_then_asInJava() {
    runChild("changes", Some("EST5EDT,M3.2.0,M11.1.0"));
}

#[test]
fn given_noVariable_when_askingForTheTimeZone_then_theOneOfTheSystem() {
    runChild("system", None);
}
