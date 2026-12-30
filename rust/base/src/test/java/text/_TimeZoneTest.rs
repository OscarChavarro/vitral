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
