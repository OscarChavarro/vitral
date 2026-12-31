use crate::java::io::TemporaryFile::TemporaryFile;
use vitral_base::java::text::_TimeZone;

const HOUR: i32 = 3600;

#[test]
fn given_rulesOfPosix_when_askingForTheOffset_then_theOneOfTheSeason() {
    let north = _TimeZone::of("CET-1CEST,M3.5.0,M10.5.0/3");
    // The clocks change at 01:00 UTC of 2024-03-31 and of 2024-10-27
    assert_eq!(HOUR, north.getOffset(1711846799));
    assert_eq!(2 * HOUR, north.getOffset(1711846800));
    assert_eq!(2 * HOUR, north.getOffset(1729990799));
    assert_eq!(HOUR, north.getOffset(1729990800));

    let south = _TimeZone::of("NZST-12NZDT,M9.5.0,M4.1.0/3");
    assert_eq!(13 * HOUR, south.getOffset(1704067200));
    assert_eq!(12 * HOUR, south.getOffset(1719792000));

    assert_eq!(3 * HOUR + HOUR / 2, _TimeZone::of("<+0330>-3:30").getOffset(0));
}

#[test]
fn given_noZoneOrAWrongOne_when_askingForTheOffset_then_utc() {
    for name in ["", ":", "nonsense", "AB3", "../nothing"] {
        assert_eq!(0, _TimeZone::of(name).getOffset(1719792000), "{name}");
    }
}

/// The values are the ones of `localtime` of the C library.
#[test]
fn given_changesOnADayOfTheYear_when_askingForTheOffset_then_theOneOfTheSeason() {
    let cases = [
        // `J60` is always the first of March
        ("CET-1CEST,J60,J300", 1677632400, HOUR, 2 * HOUR),
        ("CET-1CEST,J60,J300", 1709254800, HOUR, 2 * HOUR),
        ("CET-1CEST,J60,J300", 1729987200, 2 * HOUR, HOUR),
        // 59 is the same day, or the 29th of February of a leap year
        ("CET-1CEST,59,300/0", 1677632400, HOUR, 2 * HOUR),
        ("CET-1CEST,59,300/0", 1709168400, HOUR, 2 * HOUR),
        ("CET-1CEST,59,300/0", 1729980000, 2 * HOUR, HOUR),
        ("CET-1CEST,60,J59", 1709078400, 2 * HOUR, HOUR),
        ("CET-1CEST,60,J59", 1709254800, HOUR, 2 * HOUR),
        // A summer time with its own offset, and changes at other hours
        ("AAA3BBB4,M3.2.0,M11.1.0", 1710046800, -3 * HOUR, -4 * HOUR),
        ("EST5EDT,M3.2.0/-1,M11.1.0/+3:30", 1710043200, -5 * HOUR, -4 * HOUR),
        ("EST5EDT,M3.2.0/-1,M11.1.0/+3:30", 1730619000, -4 * HOUR, -5 * HOUR),
        // The rules of the United States when there are none
        ("AAA5BBB", 1710054000, -5 * HOUR, -4 * HOUR),
        ("AAA5BBB", 1730613600, -4 * HOUR, -5 * HOUR),
        ("AAA3BBB4", 1710046800, -3 * HOUR, -4 * HOUR),
    ];
    for (name, instant, before, after) in cases {
        let timeZone = _TimeZone::of(name);
        assert_eq!(before, timeZone.getOffset(instant - 1), "{name} before {instant}");
        assert_eq!(after, timeZone.getOffset(instant), "{name} at {instant}");
    }
    assert_eq!(-12615, _TimeZone::of("AAA+3:30:15").getOffset(0));
}

#[test]
fn given_rulesWithErrors_when_askingForTheOffset_then_utc() {
    let names = [
        "AAA3BBB4;M3.2.0,M11.1.0",
        "AAA3BBB,M3.2.0",
        "AAA3BBB,M3.2.0;M11.1.0",
        "AAA3BBB,M13.2.0,M11.1.0",
        "AAA3BBB,M3.6.0,M11.1.0",
        "AAA3BBB,M3.2.7,M11.1.0",
        "AAA3BBB,M3-2,M11.1.0",
        "AAA3BBB,J0,J300",
        "AAA3BBB,J366,J300",
        "AAA3BBB,366,1",
        "AAA3BBB,x,1",
        "AAA3BBB,1/x,2",
        "AAA3BBB,1,2,3",
        "AAA",
        "<AAA3",
        "AAA3:",
    ];
    for name in names {
        for instant in [1705000000, 1719792000] {
            assert_eq!(0, _TimeZone::of(name).getOffset(instant), "{name}");
        }
    }
}

/// The start of a file of the database: its header and its times, whose types are 1, 0
/// and 1. The first type is one hour ahead of UTC, and the second one, of summer, two.
fn tzifOf(version: u8, timeSize: usize) -> Vec<u8> {
    let mut bytes = b"TZif".to_vec();
    bytes.push(version);
    bytes.extend([0; 15]);
    // The counts: UTC, standard, leap seconds, times, types and characters
    for count in [0u32, 0, 0, 3, 2, 4] {
        bytes.extend(count.to_be_bytes());
    }
    for instant in [-1000i64, 1000, 2000] {
        bytes.extend(&instant.to_be_bytes()[8 - timeSize..]);
    }
    bytes.extend([1, 0, 1]);
    for (offset, isSummer) in [(HOUR, 0), (2 * HOUR, 1)] {
        bytes.extend(offset.to_be_bytes());
        bytes.extend([isSummer, 0]);
    }
    bytes.extend(b"ABC\0");
    bytes
}

#[test]
fn given_aFileOfTheDatabase_when_askingForTheOffset_then_theOneOfItsTimes() {
    // Arrange: the version 0 has no rule, and the other ones repeat the first part with
    // times of 64 bits
    let old = TemporaryFile::new();
    old.write(&tzifOf(0, 4));
    let new = TemporaryFile::new();
    let mut bytes = tzifOf(b'2', 4);
    bytes.extend(tzifOf(b'2', 8));
    bytes.extend(b"\nAAA-5\n");
    new.write(&bytes);

    for (file, last) in [(old, 2 * HOUR), (new, 5 * HOUR)] {
        // Act
        let timeZone = _TimeZone::of(file.name());

        // Assert
        let cases = [
            (-1001, HOUR),
            (-1000, 2 * HOUR),
            (999, 2 * HOUR),
            (1000, HOUR),
            (1999, HOUR),
            (2000, last),
            (1719792000, last),
        ];
        for (instant, offset) in cases {
            assert_eq!(offset, timeZone.getOffset(instant), "{instant}");
        }
    }
}

#[test]
fn given_aDamagedFile_when_askingForTheOffset_then_utc() {
    // Arrange
    let good = tzifOf(0, 4);
    let mut wrongMark = good.clone();
    wrongMark[0] = b'X';
    let mut wrongType = good.clone();
    wrongType[44 + 3 * 4] = 9;
    let file = TemporaryFile::new();
    let offsetOf = |bytes: &[u8]| {
        file.write(bytes);
        _TimeZone::of(file.name()).getOffset(-1000)
    };

    // Act / Assert
    assert_eq!(2 * HOUR, offsetOf(&good));
    assert_eq!(0, offsetOf(&wrongMark));
    assert_eq!(0, offsetOf(&wrongType));
    for length in 0..good.len() {
        assert_eq!(0, offsetOf(&good[..length]), "{length}");
    }
}
