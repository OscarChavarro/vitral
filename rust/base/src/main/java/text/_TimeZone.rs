use std::path::{Path, PathBuf};
use std::sync::{Arc, Mutex, PoisonError};

const SECONDS_OF_DAY: i64 = 24 * 60 * 60;

/// The rules of the local time (internal to `SimpleDateFormat`), as the C function
/// `localtime` reads them: from the variable `TZ` of the environment, that has the
/// name of a file of the database of time zones or the rules in the format of
/// POSIX, or from `/etc/localtime`. It is UTC when none of them can be read. The leap
/// seconds are not counted.
///
/// Rust port note: C++ calls `localtime_r`, and the standard library of Rust has no
/// local time. A text of `TZ` that is not in the format of POSIX gives UTC, and one with
/// a summer time without rules has the ones of the United States in every year; the C
/// library of GNU gives other times in both cases.
pub struct _TimeZone {
    /// The instants where the time ahead of UTC changes, and the one from then on, in
    /// seconds
    transitions: Vec<(i64, i32)>,
    /// Before the first transition
    initialOffset: i32,
    /// After the last transition; `None` when it does not change any more
    rule: Option<PosixRule>,
}

/// The time zone of the last value of `TZ`.
static LOCAL: Mutex<Option<(Option<String>, Arc<_TimeZone>)>> = Mutex::new(None);

/// The day of a year when the clocks change.
enum ChangeDay {
    /// `Jn`: from 1 to 365, without the 29th of February
    JulianDay(i64),
    /// `n`: from 0 to 365
    DayOfYear(i64),
    /// `Mm.w.d`: the month, the week (5 is the last one) and the day of the week, 0 for
    /// Sunday
    DayOfWeek(i64, i64, i64),
}

struct Change {
    day: ChangeDay,
    /// Seconds from the start of the day, in the local time before the change
    time: i64,
}

/// The rules of every year, in the format of POSIX: `CET-1CEST,M3.5.0,M10.5.0/3`.
struct PosixRule {
    standardOffset: i32,
    /// The offset of the summer time, its start and its end
    summer: Option<(i32, Change, Change)>,
}

/// The days from the start of 1970 to a date of the Gregorian calendar. `month`: from 0
/// to 11; `day`: from 1, and it can be out of the month.
pub fn _countDays(year: i64, month: i64, day: i64) -> i64 {
    // Years that start in March: the day of the leap years is the last one
    let year = if month < 2 { year - 1 } else { year };
    let month = (month + 10) % 12;
    let century = year.div_euclid(400);
    let yearOfCentury = year.rem_euclid(400);
    let dayOfYear = (153 * month + 2) / 5 + day - 1;
    century * 146097 + yearOfCentury * 365 + yearOfCentury / 4 - yearOfCentury / 100 + dayOfYear - 719468
}

/// The year, the month, from 0, and the day, from 1, of a number of days from the start
/// of 1970.
pub fn _dateOf(days: i64) -> (i64, i64, i64) {
    let days = days + 719468;
    let century = days.div_euclid(146097);
    let day = days.rem_euclid(146097);
    let yearOfCentury = (day - day / 1460 + day / 36524 - day / 146096) / 365;
    let dayOfYear = day - (365 * yearOfCentury + yearOfCentury / 4 - yearOfCentury / 100);
    let month = (5 * dayOfYear + 2) / 153;
    let year = century * 400 + yearOfCentury + i64::from(month >= 10);
    (year, (month + 2) % 12, dayOfYear - (153 * month + 2) / 5 + 1)
}

impl Change {
    /// The seconds from the start of 1970 to the change in a year, as if the local
    /// time was UTC.
    fn secondsOf(&self, year: i64) -> i64 {
        let start = _countDays(year, 0, 1);
        let day = match self.day {
            ChangeDay::JulianDay(day) => {
                let isLeapYear = _countDays(year + 1, 0, 1) - start == 366;
                start + day - i64::from(!(isLeapYear && day >= 60))
            }
            ChangeDay::DayOfYear(day) => start + day,
            ChangeDay::DayOfWeek(month, week, dayOfWeek) => {
                let first = _countDays(year, month - 1, 1);
                let next = _countDays(year, month, 1);
                // The first day of 1970 was a Thursday
                let mut day = first + (dayOfWeek - (first + 4)).rem_euclid(7) + (week - 1) * 7;
                while day >= next {
                    day -= 7;
                }
                day
            }
        };
        day * SECONDS_OF_DAY + self.time
    }
}

impl PosixRule {
    fn offsetAt(&self, instant: i64) -> i32 {
        let Some((summerOffset, start, end)) = &self.summer else {
            return self.standardOffset;
        };
        // Before 1970 the changes are the ones of that year, as in the C library
        let year = _dateOf(instant.div_euclid(SECONDS_OF_DAY)).0.max(1970);
        let summerStart = start.secondsOf(year) - i64::from(self.standardOffset);
        let summerEnd = end.secondsOf(year) - i64::from(*summerOffset);
        let isSummer = if summerStart > summerEnd {
            instant < summerEnd || instant >= summerStart
        } else {
            instant >= summerStart && instant < summerEnd
        };
        if isSummer { *summerOffset } else { self.standardOffset }
    }
}

/// Reads the rules in the format of POSIX.
struct PosixReader<'a> {
    text: &'a [u8],
}

impl PosixReader<'_> {
    fn read(text: &[u8]) -> Option<PosixRule> {
        let mut reader = PosixReader { text };
        reader.skipName()?;
        let standardOffset = -reader.readTime(24)? as i32;
        let mut summer = None;
        if !reader.text.is_empty() {
            reader.skipName()?;
            let mut offset = standardOffset + 3600;
            if !reader.text.is_empty() && !reader.accept(b',') {
                offset = -reader.readTime(24)? as i32;
                if !reader.text.is_empty() && !reader.accept(b',') {
                    return None;
                }
            }
            if reader.text.is_empty() {
                // The rules of the United States
                reader.text = b"M3.2.0,M11.1.0";
            }
            let start = reader.readChange()?;
            if !reader.accept(b',') {
                return None;
            }
            summer = Some((offset, start, reader.readChange()?));
        }
        reader.text.is_empty().then_some(PosixRule { standardOffset, summer })
    }

    fn accept(&mut self, symbol: u8) -> bool {
        let isNext = self.text.first() == Some(&symbol);
        if isNext {
            self.text = &self.text[1..];
        }
        isNext
    }

    /// Three letters or more, or any other name between `<` and `>`.
    fn skipName(&mut self) -> Option<()> {
        let length;
        if self.accept(b'<') {
            length = self.text.iter().position(|&c| c == b'>')?;
            self.text = &self.text[length + 1..];
        } else {
            length = self.text.iter().take_while(|c| c.is_ascii_alphabetic()).count();
            self.text = &self.text[length..];
        }
        (length >= 3).then_some(())
    }

    fn readNumber(&mut self) -> Option<i64> {
        let length = self.text.iter().take_while(|c| c.is_ascii_digit()).count();
        let (digits, rest) = self.text.split_at(length);
        self.text = rest;
        std::str::from_utf8(digits).ok()?.parse().ok()
    }

    /// `hh[:mm[:ss]]`, with an optional sign, in seconds.
    fn readTime(&mut self, largestHour: i64) -> Option<i64> {
        let isNegative = self.accept(b'-');
        if !isNegative {
            self.accept(b'+');
        }
        let mut seconds = self.readNumber()?.min(largestHour) * 3600;
        for unit in [60, 1] {
            if !self.accept(b':') {
                break;
            }
            seconds += self.readNumber()?.min(59) * unit;
        }
        Some(if isNegative { -seconds } else { seconds })
    }

    fn readChange(&mut self) -> Option<Change> {
        let day = if self.accept(b'J') {
            ChangeDay::JulianDay(self.readNumber().filter(|day| (1..=365).contains(day))?)
        } else if self.accept(b'M') {
            let month = self.readNumber().filter(|month| (1..=12).contains(month))?;
            let week = self
                .accept(b'.')
                .then(|| self.readNumber())?
                .filter(|week| (1..=5).contains(week))?;
            let dayOfWeek = self.accept(b'.').then(|| self.readNumber())?.filter(|&day| day <= 6)?;
            ChangeDay::DayOfWeek(month, week, dayOfWeek)
        } else {
            ChangeDay::DayOfYear(self.readNumber().filter(|&day| day <= 365)?)
        };
        let time = if self.accept(b'/') {
            self.readTime(167)?
        } else {
            2 * 3600
        };
        Some(Change { day, time })
    }
}

/// Reads the bytes of a file of the database.
struct TzifReader<'a> {
    bytes: &'a [u8],
}

impl<'a> TzifReader<'a> {
    fn take(&mut self, count: usize) -> Option<&'a [u8]> {
        let (part, rest) = self.bytes.split_at_checked(count)?;
        self.bytes = rest;
        Some(part)
    }

    /// The next number of `size` bytes, the highest one first.
    fn takeNumber(&mut self, size: usize) -> Option<i64> {
        let part = self.take(size)?;
        let isNegative = part[0] >= 0x80;
        Some(part.iter().fold(if isNegative { -1 } else { 0 }, |value, &byte| {
            value << 8 | i64::from(byte)
        }))
    }

    /// The header: the version and the six counts of the body.
    fn takeHeader(&mut self) -> Option<(u8, [usize; 6])> {
        if self.take(4)? != b"TZif" {
            return None;
        }
        let version = self.take(16)?[0];
        let mut counts = [0; 6];
        for count in &mut counts {
            *count = usize::try_from(self.takeNumber(4)?).ok()?;
        }
        Some((version, counts))
    }
}

impl _TimeZone {
    /// Without changes.
    fn fixed(offset: i32) -> _TimeZone {
        _TimeZone {
            transitions: Vec::new(),
            initialOffset: offset,
            rule: None,
        }
    }

    /// The local one. It is read again only when the variable `TZ` changes.
    pub fn getDefault() -> Arc<_TimeZone> {
        let name = std::env::var_os("TZ").map(|name| name.to_string_lossy().into_owned());
        let mut local = LOCAL.lock().unwrap_or_else(PoisonError::into_inner);
        if let Some((lastName, timeZone)) = &*local
            && *lastName == name
        {
            return Arc::clone(timeZone);
        }
        let timeZone = Arc::new(match &name {
            Some(name) => _TimeZone::of(name),
            None => _TimeZone::fromFile(Path::new("/etc/localtime")).unwrap_or(_TimeZone::fixed(0)),
        });
        *local = Some((name, Arc::clone(&timeZone)));
        timeZone
    }

    /// The one of a value of `TZ`.
    pub fn of(name: &str) -> _TimeZone {
        let name = name.strip_prefix(':').unwrap_or(name);
        if name.is_empty() {
            return _TimeZone::fixed(0);
        }
        let folder = std::env::var_os("TZDIR").map_or(PathBuf::from("/usr/share/zoneinfo"), PathBuf::from);
        // An absolute path does not use the folder
        _TimeZone::fromFile(&folder.join(name))
            .or_else(|| _TimeZone::fromRule(name.as_bytes()))
            .unwrap_or(_TimeZone::fixed(0))
    }

    fn fromRule(text: &[u8]) -> Option<_TimeZone> {
        let rule = PosixReader::read(text)?;
        Some(_TimeZone {
            transitions: Vec::new(),
            initialOffset: rule.standardOffset,
            rule: Some(rule),
        })
    }

    fn fromFile(path: &Path) -> Option<_TimeZone> {
        _TimeZone::fromTzif(&std::fs::read(path).ok()?)
    }

    /// The contents of a file in the format of RFC 8536. From the version 2 on, it has
    /// first a part with numbers of 32 bits, which is not needed.
    fn fromTzif(bytes: &[u8]) -> Option<_TimeZone> {
        let mut reader = TzifReader { bytes };
        let (version, mut counts) = reader.takeHeader()?;
        let mut timeSize = 4;
        if version != 0 {
            let [utc, standard, leaps, times, types, characters] = counts;
            reader.take(times * 5 + types * 6 + characters + leaps * 8 + standard + utc)?;
            counts = reader.takeHeader()?.1;
            timeSize = 8;
        }
        let [utc, standard, leaps, times, types, characters] = counts;
        let mut instants = Vec::new();
        for _ in 0..times {
            instants.push(reader.takeNumber(timeSize)?);
        }
        let typesOfTimes = reader.take(times)?;
        let mut offsets = Vec::new();
        let mut initialOffset = None;
        for _ in 0..types {
            let offset = reader.takeNumber(4)? as i32;
            let isSummer = reader.take(2)?[0] != 0;
            offsets.push(offset);
            if !isSummer {
                initialOffset.get_or_insert(offset);
            }
        }
        reader.take(characters + leaps * (timeSize + 4) + standard + utc)?;
        let mut transitions = Vec::new();
        for (instant, &timeType) in instants.into_iter().zip(typesOfTimes) {
            transitions.push((instant, *offsets.get(usize::from(timeType))?));
        }
        // The last line has the rule for the years after the last transition
        let rule = reader.bytes.trim_ascii();
        Some(_TimeZone {
            transitions,
            initialOffset: initialOffset.or(offsets.first().copied())?,
            rule: if version == 0 { None } else { PosixReader::read(rule) },
        })
    }

    /// The seconds that the local time is ahead of UTC at an instant, in seconds since
    /// the start of 1970.
    pub fn getOffset(&self, instant: i64) -> i32 {
        let count = self.transitions.partition_point(|&(start, _)| start <= instant);
        if count == self.transitions.len()
            && let Some(rule) = &self.rule
        {
            return rule.offsetAt(instant);
        }
        match count {
            0 => self.initialOffset,
            _ => self.transitions[count - 1].1,
        }
    }
}
