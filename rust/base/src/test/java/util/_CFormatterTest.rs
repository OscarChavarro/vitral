use vitral_base::java::lang::String;
use vitral_base::java::util::_FormatArgument;

fn format(text: &str, arguments: &[&dyn _FormatArgument]) -> std::string::String {
    String::format(text, arguments).to_string()
}

// The expected texts are the ones of `printf` of the C library.

#[test]
fn given_integers_when_formatting_then_asPrintf() {
    assert_eq!(
        "[   42|42   |00042|+42| 42]",
        format("[%5d|%-5d|%05d|%+d|% d]", &[&42, &42, &42, &42, &42])
    );
    assert_eq!("[ 007|-007|  ]", format("[%4.3d|%.3d|%2.0d]", &[&7, &-7, &0]));
    assert_eq!(
        "ff FF 0xff 377 0377 0",
        format("%x %X %#x %o %#o %#x", &[&255, &255, &255, &255, &255, &0])
    );
    assert_eq!("ffffffff 4294967295 -1", format("%x %u %d", &[&-1, &-1, &u32::MAX]));
    assert_eq!(
        "9223372036854775807 18446744073709551615",
        format("%lld %llu", &[&i64::MAX, &u64::MAX])
    );
    assert_eq!("[A][  B]", format("[%c][%3c]", &[&b'A', &'B']));
}

#[test]
fn given_realNumbers_when_formatting_then_asPrintf() {
    assert_eq!(
        "3.141593 3.14 3 3.",
        format(
            "%f %.2f %.0f %#.0f",
            &[&3.14159265, &3.14159265, &3.14159265, &3.14159265]
        )
    );
    assert_eq!(
        "0 2 2 0.12 0.1",
        format("%.0f %.0f %.0f %.2f %.1f", &[&0.5, &1.5, &2.5, &0.125, &0.05])
    );
    assert_eq!(
        "1.234560e+02 1.E+100 5e-324",
        format("%e %#.0E %.0e", &[&123.456, &1e100, &5e-324])
    );
    assert_eq!(
        "100000 1e+06 0.0001 1e-05 123.457",
        format("%g %g %g %g %g", &[&1e5, &1e6, &1e-4, &1e-5, &123.4567])
    );
    assert_eq!(
        "0 1.00000 0.1 0.10000000000000001",
        format("%g %#g %.3g %.17g", &[&0.0, &1.0, &0.1, &0.1])
    );
    assert_eq!(
        "[  -inf][nan   ][INF][ inf]",
        format(
            "[%06f][%-6f][%F][% g]",
            &[&f64::NEG_INFINITY, &f64::NAN, &f64::INFINITY, &f64::INFINITY]
        )
    );
    assert_eq!("-0.000000 -0001.50", format("%f %08.2f", &[&-0.0, &-1.5]));
    assert_eq!(
        "0x1p+0 0x1.8p+1 0x1.ap+0 0x0p+0",
        format("%a %a %.1a %a", &[&1.0, &3.0, &1.6, &0.0])
    );
}

#[test]
fn given_textsAndWidthsAsArguments_when_formatting_then_asPrintf() {
    let name = String::from("name");
    assert_eq!(
        "[  name][na    ][name]",
        format("[%6s][%-6.2s][%s]", &[&name, &"name", &&name])
    );
    assert_eq!(
        "[    7][7    ][1.50]",
        format("[%*d][%*d][%.*f]", &[&5, &7, &-5, &7, &2, &1.5])
    );
    assert_eq!("100% 5", format("100%% %d", &[&5]));
}
