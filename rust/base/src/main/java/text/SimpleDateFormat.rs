use crate::java::lang::{IllegalArgumentException, String, StringBuilder};
use crate::java::text::{_TimeZone, _countDays, _dateOf, ParseException};
use crate::java::util::Date;

const MONTHS: [&str; 12] = [
    "January",
    "February",
    "March",
    "April",
    "May",
    "June",
    "July",
    "August",
    "September",
    "October",
    "November",
    "December",
];

const SECONDS_OF_DAY: i64 = 24 * 60 * 60;

/// Emulation of `java.text.SimpleDateFormat`, in the local time and with the names of
/// the English language: writes and reads the dates with a pattern.
///
/// The letters of the patterns are `y`, `M` (from three on, the name of the month),
/// `d`, `H`, `m`, `s` and `S`, and the calendar is the Gregorian one also before 1582.
///
/// Rust port note: `_TimeZone` gives the local time.
pub struct SimpleDateFormat {
    pattern: String,
}

/// A date without time zone; the fields can be out of their ranges.
#[derive(Clone, Copy)]
struct Fields {
    year: i64,
    /// From 0
    month: i64,
    day: i64,
    hour: i64,
    minute: i64,
    second: i64,
}

impl Fields {
    /// The seconds from the start of 1970 to this date, of the Gregorian calendar.
    fn countSeconds(&self) -> i64 {
        let year = self.year + self.month.div_euclid(12);
        let days = _countDays(year, self.month.rem_euclid(12), self.day);
        ((days * 24 + self.hour) * 60 + self.minute) * 60 + self.second
    }

    /// The local time of an instant, in seconds.
    fn at(instant: i64, timeZone: &_TimeZone) -> Fields {
        let seconds = instant + i64::from(timeZone.getOffset(instant));
        let (year, month, day) = _dateOf(seconds.div_euclid(SECONDS_OF_DAY));
        let time = seconds.rem_euclid(SECONDS_OF_DAY);
        Fields {
            year,
            month,
            day,
            hour: time / 3600,
            minute: time / 60 % 60,
            second: time % 60,
        }
    }

    /// The instant of this local time, as Java chooses it when the clocks change: the
    /// second one of a time that happened twice, and one hour later for a time that
    /// did not exist.
    fn toInstant(self, timeZone: &_TimeZone) -> i64 {
        let offsetAt = |instant: i64| i64::from(timeZone.getOffset(instant));
        let wanted = self.countSeconds();
        let before = offsetAt(wanted - SECONDS_OF_DAY);
        let after = offsetAt(wanted + SECONDS_OF_DAY);
        let second = wanted - after;
        if offsetAt(second) == after {
            return second;
        }
        wanted - before
    }
}

fn appendNumber(out: &mut StringBuilder, value: i64, width: i32) {
    let digits = String::valueOf(value);
    for _ in digits.length()..width {
        out.append(b'0');
    }
    out.append(digits);
}

fn isLetter(symbol: u8) -> bool {
    symbol.is_ascii_alphabetic()
}

/// How many times the symbol at `index` is repeated from there.
fn countRepetitions(pattern: &String, index: i32) -> i32 {
    let symbol = pattern.charAt(index);
    let mut count = 1;
    while pattern.charAt(index + count) == symbol {
        count += 1;
    }
    count
}

/// The number of the month whose name, or its first three letters, is at `offset`, and
/// the length of the text found.
fn findMonth(text: &String, offset: i32) -> Option<(i64, i32)> {
    let rest = text.substring(offset).toLowerCase();
    let mut found = None;
    let mut length = 0;
    for (month, name) in (0..).zip(MONTHS) {
        let name = String::from(name).toLowerCase();
        for candidate in [name.substring_int(0, 3), name] {
            if rest.startsWith(&candidate) && candidate.length() > length {
                length = candidate.length();
                found = Some((month, length));
            }
        }
    }
    found
}

impl SimpleDateFormat {
    /// An error when the pattern has a letter, out of single quotes, that is not one of
    /// the above.
    pub fn new(pattern: impl AsRef<[u8]>) -> Result<SimpleDateFormat, IllegalArgumentException> {
        let pattern = String::from(pattern.as_ref());
        SimpleDateFormat::checkPattern(&pattern)?;
        Ok(SimpleDateFormat { pattern })
    }

    fn checkPattern(pattern: &String) -> Result<(), IllegalArgumentException> {
        let mut isQuoted = false;
        for &symbol in pattern.c_str() {
            if symbol == b'\'' {
                isQuoted = !isQuoted;
            } else if !isQuoted && isLetter(symbol) && !b"yMdHmsS".contains(&symbol) {
                let problem = if b"GYLwWDFEuakKhzZX".contains(&symbol) {
                    "Unsupported"
                } else {
                    "Illegal"
                };
                return Err(IllegalArgumentException::new(format!(
                    "{problem} pattern character '{}'",
                    char::from(symbol)
                )));
            }
        }
        if isQuoted {
            return Err(IllegalArgumentException::new("Unterminated quote"));
        }
        Ok(())
    }

    pub fn format(&self, date: &Date) -> String {
        // The milliseconds are never negative
        let millis = date.getTime().rem_euclid(1000);
        let fields = Fields::at(date.getTime().div_euclid(1000), &_TimeZone::getDefault());

        let pattern = &self.pattern;
        let mut out = StringBuilder::new();
        let mut isQuoted = false;
        let mut i = 0;
        while i < pattern.length() {
            let symbol = pattern.charAt(i);
            if symbol == b'\'' {
                if pattern.charAt(i + 1) == b'\'' {
                    out.append(b'\'');
                    i += 1;
                } else {
                    isQuoted = !isQuoted;
                }
                i += 1;
                continue;
            }
            if isQuoted || !isLetter(symbol) {
                out.append(symbol);
                i += 1;
                continue;
            }
            let count = countRepetitions(pattern, i);
            i += count;
            let value = match symbol {
                b'y' if count == 2 => fields.year % 100,
                b'y' => fields.year,
                b'M' if count >= 3 => {
                    let name = MONTHS[fields.month as usize];
                    out.append(if count == 3 { &name[..3] } else { name });
                    continue;
                }
                b'M' => fields.month + 1,
                b'd' => fields.day,
                b'H' => fields.hour,
                b'm' => fields.minute,
                b's' => fields.second,
                _ => millis,
            };
            appendNumber(&mut out, value, count);
        }
        out.toString()
    }

    /// Reads the date at the start of the text; what is after it is not looked at. As in
    /// Java, a number out of its range changes the next field (the month 13 is the
    /// January of the next year), and the fields that are not in the pattern are the
    /// ones of the start of 1970. An error when the text does not have the format.
    pub fn parse(&self, text: impl AsRef<[u8]>) -> Result<Date, ParseException> {
        let text = &String::from(text.as_ref());
        let pattern = &self.pattern;
        let failAt = |at: i32| Err(ParseException::new_int(format!("Unparseable date: \"{text}\""), at));
        let mut fields = Fields {
            year: 1970,
            month: 0,
            day: 1,
            hour: 0,
            minute: 0,
            second: 0,
        };
        let mut millis = 0;

        // The hundred years where the years of two digits are start 80 years ago
        let timeZone = _TimeZone::getDefault();
        let mut centuryFields = Fields::at(Date::new().getTime().div_euclid(1000), &timeZone);
        centuryFields.year -= 80;
        let centuryStart = centuryFields.toInstant(&timeZone);
        let mut isAmbiguousYear = false;

        let mut at = 0;
        let mut isQuoted = false;
        let mut i = 0;
        while i < pattern.length() {
            let symbol = pattern.charAt(i);
            if isQuoted || !isLetter(symbol) {
                i += 1;
                if symbol == b'\'' {
                    if pattern.charAt(i) != b'\'' {
                        isQuoted = !isQuoted;
                        continue;
                    }
                    i += 1;
                }
                if at >= text.length() || text.charAt(at) != symbol {
                    return failAt(at);
                }
                at += 1;
                continue;
            }

            let count = countRepetitions(pattern, i);
            i += count;
            // The blanks count as part of the field
            let fieldStart = at;
            while matches!(text.charAt(at), b' ' | b'\t') {
                at += 1;
            }
            if at >= text.length() {
                return failAt(fieldStart);
            }
            if symbol == b'M' && count >= 3 {
                let Some((month, length)) = findMonth(text, fieldStart) else {
                    return failAt(at);
                };
                fields.month = month;
                at = fieldStart + length;
                continue;
            }

            // Next to another number, this one has only the places of the pattern
            let next = pattern.charAt(i);
            let isLimited = isLetter(next) && !(next == b'M' && countRepetitions(pattern, i) >= 3);
            let end = if isLimited { fieldStart + count } else { text.length() };
            let start = at;
            let isNegative = text.charAt(at) == b'-';
            if isNegative {
                at += 1;
            }
            let firstDigit = at;
            let mut number = Some(0i64);
            while at < end && text.charAt(at).is_ascii_digit() {
                let digit = i64::from(text.charAt(at) - b'0');
                number = number
                    .and_then(|number| number.checked_mul(10))
                    .and_then(|number| number.checked_sub(digit));
                at += 1;
            }
            let digits = at - firstDigit;
            if digits <= 0 || end > text.length() {
                return failAt(start);
            }
            // `number` is the opposite of the digits, whose range has one more value.
            // The fields have 32 bits: of a larger number, Java takes the lowest ones, or
            // the limit when it does not fit in 64
            let value = i64::from(
                match if isNegative {
                    number
                } else {
                    number.and_then(i64::checked_neg)
                } {
                    Some(number) => number as i32,
                    None if isNegative => i32::MIN,
                    None => i32::MAX,
                },
            );
            match symbol {
                b'y' => {
                    fields.year = value;
                    if count <= 2 && digits == 2 && !isNegative {
                        let first = centuryFields.year;
                        fields.year = first - first % 100 + value + if value < first % 100 { 100 } else { 0 };
                        isAmbiguousYear = value == first % 100;
                    }
                }
                b'M' => fields.month = value - 1,
                b'd' => fields.day = value,
                b'H' => fields.hour = value,
                b'm' => fields.minute = value,
                b's' => fields.second = value,
                _ => millis = value,
            }
        }

        let mut seconds = fields.toInstant(&timeZone);
        if isAmbiguousYear && seconds < centuryStart {
            fields.year += 100;
            seconds = fields.toInstant(&timeZone);
        }
        Ok(Date::new_long(seconds.wrapping_mul(1000).wrapping_add(millis)))
    }
}
