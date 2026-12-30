use std::sync::LazyLock;

use crate::java::util::zip::{_HuffmanTable, _HuffmanTableType};

/// What `_InflateDecoder` does next.
#[derive(Clone, Copy, PartialEq)]
enum Mode {
    Header,
    DictionaryCheck,
    Dictionary,
    Block,
    Stored,
    StoredBytes,
    Table,
    CodeLengthLengths,
    CodeLengths,
    Literal,
    LengthExtra,
    Distance,
    DistanceExtra,
    Copy,
    Check,
    Done,
    Bad,
}

/// How a call of `_InflateDecoder.decode` ended.
#[derive(Clone, Copy, PartialEq)]
pub enum _InflateStatus {
    /// The input or the space for the output ran out
    Paused,
    DictionaryNeeded,
    Ended,
    Damaged,
}

/// The input and the output of a call, and how many bytes were used.
struct Streams<'a> {
    input: &'a [u8],
    inputPosition: usize,
    output: &'a mut [u8],
    outputPosition: usize,
    /// The bytes of the output that are already in the checksum
    checkedPosition: usize,
}

/// The two codes of a block.
struct Codes {
    literals: _HuffmanTable,
    distances: _HuffmanTable,
}

/// False when the input or the output ran out. The error is the message of zlib.
type Step = Result<bool, &'static str>;

const WINDOW_SIZE: usize = 32768;
const ADLER_MODULUS: u32 = 65521;
/// How many bytes can be added before a remainder is needed
const ADLER_RUN: usize = 5552;
const LENGTH_BASE: [u16; 29] = [
    3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258,
];
const LENGTH_EXTRA: [u8; 29] = [
    0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0,
];
const LONGEST_COPY: usize = 258;
const DISTANCE_BASE: [u16; 30] = [
    1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145,
    8193, 12289, 16385, 24577,
];
const DISTANCE_EXTRA: [u8; 30] = [
    0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13,
];
const CODE_LENGTH_ORDER: [usize; 19] = [16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15];
const END_OF_BLOCK: u32 = 256;

/// The codes of the blocks without their own ones.
static FIXED_CODES: LazyLock<Codes> = LazyLock::new(|| {
    let mut lengths = [8; 288];
    lengths[144..256].fill(9);
    lengths[256..280].fill(7);
    let mut codes = Codes::new();
    codes.literals.build(&lengths, _HuffmanTableType::Data);
    // The last two have codes, but no meaning
    codes.distances.build(&[5; 32], _HuffmanTableType::Data);
    codes
});

impl Codes {
    fn new() -> Codes {
        Codes {
            literals: _HuffmanTable::new(),
            distances: _HuffmanTable::new(),
        }
    }
}

/// The decoder of DEFLATE (RFC 1951), alone or in the format of zlib (RFC 1950),
/// that `Inflater` has instead of the library zlib (internal), with its messages. It
/// is a state machine that stops where the input or the output ends, and goes on in
/// the next call. It takes from the input only the bytes that it needs.
pub struct _InflateDecoder {
    nowrap: bool,
    mode: Mode,
    /// Bits taken from the input that are not used yet, from the lowest one
    hold: u64,
    bits: u32,
    isLastBlock: bool,
    /// The bytes that remain in a stored block
    storedLength: usize,
    literalCount: usize,
    distanceCount: usize,
    codeLengthCount: usize,
    /// How many elements `lengths` has
    have: usize,
    lengths: [u8; 320],
    codeLengths: _HuffmanTable,
    /// The ones of the last block with its own codes
    dynamicCodes: Codes,
    isFixed: bool,
    symbol: usize,
    copyLength: usize,
    copyDistance: usize,
    /// The last bytes of the output of the calls before, in a circle
    window: Vec<u8>,
    windowPosition: usize,
    windowCount: usize,
    /// The ADLER-32 of the output, or the one of the dictionary that is needed
    check: u32,
    adler: u32,
    message: &'static str,
}

impl _InflateDecoder {
    /// `nowrap`: true for data without the header and the checksum of zlib.
    pub fn new(nowrap: bool) -> _InflateDecoder {
        let mut decoder = _InflateDecoder {
            nowrap,
            mode: Mode::Bad,
            hold: 0,
            bits: 0,
            isLastBlock: false,
            storedLength: 0,
            literalCount: 0,
            distanceCount: 0,
            codeLengthCount: 0,
            have: 0,
            lengths: [0; 320],
            codeLengths: _HuffmanTable::new(),
            dynamicCodes: Codes::new(),
            isFixed: false,
            symbol: 0,
            copyLength: 0,
            copyDistance: 0,
            window: vec![0; WINDOW_SIZE],
            windowPosition: 0,
            windowCount: 0,
            check: 0,
            adler: 0,
            message: "",
        };
        decoder.reset();
        decoder
    }

    /// To begin with other data.
    pub fn reset(&mut self) {
        self.mode = if self.nowrap { Mode::Block } else { Mode::Header };
        self.hold = 0;
        self.bits = 0;
        self.isLastBlock = false;
        self.windowPosition = 0;
        self.windowCount = 0;
        self.check = 1;
        if !self.nowrap {
            self.adler = 1;
        }
        self.message = "";
    }

    /// The ADLER-32 that zlib gives; 0 without its format.
    pub fn getAdler(&self) -> u32 {
        self.adler
    }

    /// What is wrong in the data, or an empty text.
    pub fn getMessage(&self) -> &'static str {
        self.message
    }

    /// False when it is not the dictionary of the data, or when they do not need
    /// one now.
    pub fn setDictionary(&mut self, dictionary: &[u8]) -> bool {
        if !self.nowrap {
            if self.mode != Mode::Dictionary || adlerOf(1, dictionary) != self.check {
                return false;
            }
            self.check = 1;
            self.mode = Mode::Block;
        }
        self.keep(dictionary);
        true
    }

    /// Decodes as much as it can. Gives how it ended, the bytes used of the input and
    /// the bytes written to the output.
    pub fn decode(&mut self, input: &[u8], output: &mut [u8]) -> (_InflateStatus, usize, usize) {
        let mut streams = Streams {
            input,
            inputPosition: 0,
            output,
            outputPosition: 0,
            checkedPosition: 0,
        };
        let status = loop {
            match self.mode {
                Mode::Done => break _InflateStatus::Ended,
                Mode::Dictionary => break _InflateStatus::DictionaryNeeded,
                Mode::Bad => break _InflateStatus::Damaged,
                _ => {}
            }
            match self.step(&mut streams) {
                Ok(true) => {}
                Ok(false) => break _InflateStatus::Paused,
                Err(message) => {
                    self.message = message;
                    self.mode = Mode::Bad;
                }
            }
        };
        if !self.nowrap {
            if self.mode != Mode::Dictionary {
                self.updateCheck(&mut streams);
            }
            self.adler = self.check;
        }
        let Streams {
            inputPosition,
            output,
            outputPosition,
            ..
        } = streams;
        self.keep(&output[..outputPosition]);
        (status, inputPosition, outputPosition)
    }

    fn step(&mut self, streams: &mut Streams) -> Step {
        match self.mode {
            Mode::Header => self.readHeader(streams),
            Mode::DictionaryCheck => self.readDictionaryCheck(streams),
            Mode::Block => self.readBlock(streams),
            Mode::Stored => self.readStored(streams),
            Mode::StoredBytes => Ok(self.copyStored(streams)),
            Mode::Table => self.readTable(streams),
            Mode::CodeLengthLengths => self.readCodeLengthLengths(streams),
            Mode::CodeLengths => self.readCodeLengths(streams),
            Mode::Literal => self.readLiterals(streams),
            Mode::LengthExtra => Ok(self.readLengthExtra(streams)),
            Mode::Distance => self.readDistance(streams),
            Mode::DistanceExtra => Ok(self.readDistanceExtra(streams)),
            Mode::Copy => self.copy(streams),
            Mode::Check => self.readCheck(streams),
            Mode::Dictionary | Mode::Done | Mode::Bad => Ok(false),
        }
    }

    /// Holds at least `count` bits (up to 32); false when the input ends first.
    fn need(&mut self, streams: &mut Streams, count: u32) -> bool {
        while self.bits < count {
            let Some(&byte) = streams.input.get(streams.inputPosition) else {
                return false;
            };
            streams.inputPosition += 1;
            self.hold |= u64::from(byte) << self.bits;
            self.bits += 8;
        }
        true
    }

    /// The next `count` bits, that are used.
    fn take(&mut self, count: u32) -> usize {
        let value = self.hold & ((1 << count) - 1);
        self.hold >>= count;
        self.bits -= count;
        value as usize
    }

    /// Up to the next byte.
    fn dropPartialByte(&mut self) {
        self.take(self.bits % 8);
    }

    /// The symbol of the next code and the length of this one, which is not used
    /// yet; `None` when the input ends first.
    fn peekCode(
        &mut self,
        streams: &mut Streams,
        tableOf: fn(&_InflateDecoder) -> &_HuffmanTable,
    ) -> Option<(u32, u32)> {
        loop {
            let (symbol, length) = tableOf(self).find(self.hold);
            if length <= self.bits {
                return Some((symbol, length));
            }
            if !self.need(streams, self.bits + 1) {
                return None;
            }
        }
    }

    fn codes(&self) -> &Codes {
        if self.isFixed { &FIXED_CODES } else { &self.dynamicCodes }
    }

    fn readHeader(&mut self, streams: &mut Streams) -> Step {
        if !self.need(streams, 16) {
            return Ok(false);
        }
        let method = self.hold & 0xFF;
        let flags = self.hold >> 8 & 0xFF;
        if !(method * 256 + flags).is_multiple_of(31) {
            return Err("incorrect header check");
        }
        if method & 15 != 8 {
            return Err("unknown compression method");
        }
        if method >> 4 > 7 {
            return Err("invalid window size");
        }
        self.take(16);
        self.mode = if flags & 0x20 != 0 {
            Mode::DictionaryCheck
        } else {
            Mode::Block
        };
        Ok(true)
    }

    fn readDictionaryCheck(&mut self, streams: &mut Streams) -> Step {
        if !self.need(streams, 32) {
            return Ok(false);
        }
        self.check = (self.take(32) as u32).swap_bytes();
        self.mode = Mode::Dictionary;
        Ok(true)
    }

    fn readBlock(&mut self, streams: &mut Streams) -> Step {
        if self.isLastBlock {
            self.dropPartialByte();
            self.mode = Mode::Check;
            return Ok(true);
        }
        if !self.need(streams, 3) {
            return Ok(false);
        }
        self.isLastBlock = self.take(1) != 0;
        self.mode = match self.take(2) {
            0 => {
                self.dropPartialByte();
                Mode::Stored
            }
            1 => {
                self.isFixed = true;
                Mode::Literal
            }
            2 => Mode::Table,
            _ => return Err("invalid block type"),
        };
        Ok(true)
    }

    fn readStored(&mut self, streams: &mut Streams) -> Step {
        if !self.need(streams, 32) {
            return Ok(false);
        }
        let length = self.hold & 0xFFFF;
        if length != !(self.hold >> 16) & 0xFFFF {
            return Err("invalid stored block lengths");
        }
        self.take(32);
        self.storedLength = length as usize;
        self.mode = Mode::StoredBytes;
        Ok(true)
    }

    fn copyStored(&mut self, streams: &mut Streams) -> bool {
        let count = self
            .storedLength
            .min(streams.input.len() - streams.inputPosition)
            .min(streams.output.len() - streams.outputPosition);
        streams.output[streams.outputPosition..streams.outputPosition + count]
            .copy_from_slice(&streams.input[streams.inputPosition..streams.inputPosition + count]);
        streams.inputPosition += count;
        streams.outputPosition += count;
        self.storedLength -= count;
        if self.storedLength > 0 {
            return false;
        }
        self.mode = Mode::Block;
        true
    }

    fn readTable(&mut self, streams: &mut Streams) -> Step {
        if !self.need(streams, 14) {
            return Ok(false);
        }
        self.literalCount = self.take(5) + 257;
        self.distanceCount = self.take(5) + 1;
        self.codeLengthCount = self.take(4) + 4;
        if self.literalCount > 286 || self.distanceCount > 30 {
            return Err("too many length or distance symbols");
        }
        self.have = 0;
        self.mode = Mode::CodeLengthLengths;
        Ok(true)
    }

    fn readCodeLengthLengths(&mut self, streams: &mut Streams) -> Step {
        while self.have < self.codeLengthCount {
            if !self.need(streams, 3) {
                return Ok(false);
            }
            self.lengths[CODE_LENGTH_ORDER[self.have]] = self.take(3) as u8;
            self.have += 1;
        }
        for &symbol in &CODE_LENGTH_ORDER[self.have..] {
            self.lengths[symbol] = 0;
        }
        let lengths = &self.lengths[..CODE_LENGTH_ORDER.len()];
        if !self.codeLengths.build(lengths, _HuffmanTableType::CodeLengths) {
            return Err("invalid code lengths set");
        }
        self.have = 0;
        self.mode = Mode::CodeLengths;
        Ok(true)
    }

    fn readCodeLengths(&mut self, streams: &mut Streams) -> Step {
        let total = self.literalCount + self.distanceCount;
        while self.have < total {
            let Some((symbol, length)) = self.peekCode(streams, |decoder| &decoder.codeLengths) else {
                return Ok(false);
            };
            if symbol < 16 {
                self.take(length);
                self.lengths[self.have] = symbol as u8;
                self.have += 1;
                continue;
            }
            let (extra, base) = match symbol {
                16 => (2, 3),
                17 => (3, 3),
                _ => (7, 11),
            };
            if !self.need(streams, length + extra) {
                return Ok(false);
            }
            self.take(length);
            let mut value = 0;
            if symbol == 16 {
                if self.have == 0 {
                    return Err("invalid bit length repeat");
                }
                value = self.lengths[self.have - 1];
            }
            let end = self.have + base + self.take(extra);
            if end > total {
                return Err("invalid bit length repeat");
            }
            self.lengths[self.have..end].fill(value);
            self.have = end;
        }
        if self.lengths[END_OF_BLOCK as usize] == 0 {
            return Err("invalid code -- missing end-of-block");
        }
        let (literals, distances) = self.lengths[..total].split_at(self.literalCount);
        if !self.dynamicCodes.literals.build(literals, _HuffmanTableType::Data) {
            return Err("invalid literal/lengths set");
        }
        if !self.dynamicCodes.distances.build(distances, _HuffmanTableType::Data) {
            return Err("invalid distances set");
        }
        self.isFixed = false;
        self.mode = Mode::Literal;
        Ok(true)
    }

    /// Up to a length, or to the end of the block.
    fn readLiterals(&mut self, streams: &mut Streams) -> Step {
        loop {
            // The bits of a byte of a call before could not go back to the input
            if self.bits < 8 {
                self.readFast(streams);
            }
            let Some((symbol, length)) = self.peekCode(streams, |decoder| &decoder.codes().literals) else {
                return Ok(false);
            };
            if symbol < END_OF_BLOCK {
                if streams.outputPosition >= streams.output.len() {
                    return Ok(false);
                }
                self.take(length);
                streams.output[streams.outputPosition] = symbol as u8;
                streams.outputPosition += 1;
                continue;
            }
            self.take(length);
            if symbol == END_OF_BLOCK {
                self.mode = Mode::Block;
                return Ok(true);
            }
            self.symbol = (symbol - END_OF_BLOCK - 1) as usize;
            if self.symbol >= LENGTH_BASE.len() {
                return Err("invalid literal/length code");
            }
            self.mode = Mode::LengthExtra;
            return Ok(true);
        }
    }

    /// The literals and the copies while there is enough input and output for any of
    /// them. It stops before the end of the block, and before anything wrong or that
    /// needs the window.
    fn readFast(&mut self, streams: &mut Streams) {
        let codes = if self.isFixed {
            &*FIXED_CODES
        } else {
            &self.dynamicCodes
        };
        let mut hold = self.hold;
        let mut bits = self.bits;
        let mut inputPosition = streams.inputPosition;
        let mut outputPosition = streams.outputPosition;
        while outputPosition + LONGEST_COPY <= streams.output.len() {
            let Some(next) = streams.input[inputPosition..].first_chunk::<8>() else {
                break;
            };
            // At least 56 bits; a code with its extra bits and the ones of its
            // distance has 48
            hold |= u64::from_le_bytes(*next) << bits;
            inputPosition += (63 - bits as usize) / 8;
            bits |= 56;

            let (symbol, length) = codes.literals.find(hold);
            if symbol < END_OF_BLOCK {
                streams.output[outputPosition] = symbol as u8;
                outputPosition += 1;
                hold >>= length;
                bits -= length;
                continue;
            }
            let lengthSymbol = symbol.wrapping_sub(END_OF_BLOCK + 1) as usize;
            if lengthSymbol >= LENGTH_BASE.len() {
                break;
            }
            let mut used = length;
            let mut takeExtra = |extra: u8| {
                let value = (hold >> used) as usize & ((1 << extra) - 1);
                used += u32::from(extra);
                value
            };
            let count = usize::from(LENGTH_BASE[lengthSymbol]) + takeExtra(LENGTH_EXTRA[lengthSymbol]);
            let (distanceSymbol, distanceLength) = codes.distances.find(hold >> used);
            let distanceSymbol = distanceSymbol as usize;
            if distanceSymbol >= DISTANCE_BASE.len() {
                break;
            }
            used += distanceLength;
            let extra = u32::from(DISTANCE_EXTRA[distanceSymbol]);
            let distance = usize::from(DISTANCE_BASE[distanceSymbol]) + ((hold >> used) as usize & ((1 << extra) - 1));
            used += extra;
            if distance > outputPosition {
                break;
            }
            copyWithin(streams.output, outputPosition - distance, outputPosition, count);
            outputPosition += count;
            hold >>= used;
            bits -= used;
        }
        // The whole bytes that were not used go back to the input
        inputPosition -= (bits / 8) as usize;
        self.bits = bits % 8;
        self.hold = hold & ((1 << self.bits) - 1);
        streams.inputPosition = inputPosition;
        streams.outputPosition = outputPosition;
    }

    fn readLengthExtra(&mut self, streams: &mut Streams) -> bool {
        let extra = u32::from(LENGTH_EXTRA[self.symbol]);
        if !self.need(streams, extra) {
            return false;
        }
        self.copyLength = usize::from(LENGTH_BASE[self.symbol]) + self.take(extra);
        self.mode = Mode::Distance;
        true
    }

    fn readDistance(&mut self, streams: &mut Streams) -> Step {
        let Some((symbol, length)) = self.peekCode(streams, |decoder| &decoder.codes().distances) else {
            return Ok(false);
        };
        self.take(length);
        self.symbol = symbol as usize;
        if self.symbol >= DISTANCE_BASE.len() {
            return Err("invalid distance code");
        }
        self.mode = Mode::DistanceExtra;
        Ok(true)
    }

    fn readDistanceExtra(&mut self, streams: &mut Streams) -> bool {
        let extra = u32::from(DISTANCE_EXTRA[self.symbol]);
        if !self.need(streams, extra) {
            return false;
        }
        self.copyDistance = usize::from(DISTANCE_BASE[self.symbol]) + self.take(extra);
        self.mode = Mode::Copy;
        true
    }

    /// Repeats bytes of this output, or of the ones of the calls before.
    fn copy(&mut self, streams: &mut Streams) -> Step {
        let space = streams.output.len() - streams.outputPosition;
        if space == 0 {
            return Ok(false);
        }
        // Not before there is space for the output, as zlib does
        if self.copyDistance > self.windowCount + streams.outputPosition {
            return Err("invalid distance too far back");
        }
        let mut count = self.copyLength.min(space);
        self.copyLength -= count;
        while count > 0 && self.copyDistance > streams.outputPosition {
            // `behind` bytes before the start of this output
            let behind = self.copyDistance - streams.outputPosition;
            let from = (self.windowPosition + WINDOW_SIZE - behind) % WINDOW_SIZE;
            let part = count.min(behind).min(WINDOW_SIZE - from);
            streams.output[streams.outputPosition..streams.outputPosition + part]
                .copy_from_slice(&self.window[from..from + part]);
            streams.outputPosition += part;
            count -= part;
        }
        if count > 0 {
            let from = streams.outputPosition - self.copyDistance;
            copyWithin(streams.output, from, streams.outputPosition, count);
            streams.outputPosition += count;
        }
        if self.copyLength > 0 {
            return Ok(false);
        }
        self.mode = Mode::Literal;
        Ok(true)
    }

    fn readCheck(&mut self, streams: &mut Streams) -> Step {
        if !self.nowrap {
            if !self.need(streams, 32) {
                return Ok(false);
            }
            self.updateCheck(streams);
            if (self.hold as u32).swap_bytes() != self.check {
                return Err("incorrect data check");
            }
            self.take(32);
        }
        self.mode = Mode::Done;
        Ok(true)
    }

    fn updateCheck(&mut self, streams: &mut Streams) {
        self.check = adlerOf(
            self.check,
            &streams.output[streams.checkedPosition..streams.outputPosition],
        );
        streams.checkedPosition = streams.outputPosition;
    }

    /// Puts the last bytes in the window.
    fn keep(&mut self, bytes: &[u8]) {
        let bytes = &bytes[bytes.len().saturating_sub(WINDOW_SIZE)..];
        let (first, second) = bytes.split_at(bytes.len().min(WINDOW_SIZE - self.windowPosition));
        self.window[self.windowPosition..self.windowPosition + first.len()].copy_from_slice(first);
        self.window[..second.len()].copy_from_slice(second);
        self.windowPosition = (self.windowPosition + bytes.len()) % WINDOW_SIZE;
        self.windowCount = (self.windowCount + bytes.len()).min(WINDOW_SIZE);
    }
}

/// Copies `count` bytes to `to`, from first to last: the ones that were just copied
/// repeat when both ranges overlap.
#[inline]
fn copyWithin(bytes: &mut [u8], from: usize, to: usize, count: usize) {
    let distance = to - from;
    if distance >= count {
        bytes.copy_within(from..from + count, to);
    } else if distance == 1 {
        let value = bytes[from];
        bytes[to..to + count].fill(value);
    } else {
        for i in to..to + count {
            bytes[i] = bytes[i - distance];
        }
    }
}

/// The ADLER-32 of the bytes, after the ones of `before`.
fn adlerOf(before: u32, bytes: &[u8]) -> u32 {
    let mut low = before & 0xFFFF;
    let mut high = before >> 16;
    for run in bytes.chunks(ADLER_RUN) {
        for &byte in run {
            low += u32::from(byte);
            high += low;
        }
        low %= ADLER_MODULUS;
        high %= ADLER_MODULUS;
    }
    high << 16 | low
}
