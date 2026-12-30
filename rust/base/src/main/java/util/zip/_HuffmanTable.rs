/// A Huffman code of DEFLATE (internal to `_InflateDecoder`): the symbol of each
/// group of bits, as they come in the data.
///
/// The codes of up to `ROOT_BITS` bits are in the first part of the table. The
/// longer ones with the same first bits are in another part, whose place is in the
/// first one.
pub struct _HuffmanTable {
    entries: Vec<u32>,
}

/// The codes that zlib accepts when they do not use all the groups of bits.
#[derive(Clone, Copy, PartialEq)]
pub enum _HuffmanTableType {
    /// The code of the lengths of the other codes
    CodeLengths,
    /// The other ones, that can have only one code, of one bit
    Data,
}

/// Mark of an entry that is the place of another part of the table.
const LINK: u32 = 1 << 31;

impl _HuffmanTable {
    pub const LONGEST: usize = 15;
    /// The symbol of a group of bits that is not a code
    pub const NO_SYMBOL: u32 = 0xFFFF;
    const ROOT_BITS: usize = 10;

    pub fn new() -> _HuffmanTable {
        _HuffmanTable { entries: Vec::new() }
    }

    /// The symbol of the code at the start of the bits, and the length of the code.
    #[inline]
    pub fn find(&self, bits: u64) -> (u32, u32) {
        let mut entry = self.entries[bits as usize & ((1 << _HuffmanTable::ROOT_BITS) - 1)];
        if entry & LINK != 0 {
            // The place of the part and the number of bits of its index
            let index = (bits >> _HuffmanTable::ROOT_BITS) as usize & ((1 << (entry & 15)) - 1);
            entry = self.entries[((entry & !LINK) >> 4) as usize + index];
        }
        (entry >> 4, entry & 15)
    }

    /// `lengths`: the one of the code of each symbol, 0 without a code. Gives false
    /// when zlib rejects the set: there are too many codes, or some are lacking.
    pub fn build(&mut self, lengths: &[u8], tableType: _HuffmanTableType) -> bool {
        let mut counts = [0; _HuffmanTable::LONGEST + 1];
        for &length in lengths {
            counts[usize::from(length)] += 1;
        }
        let codes = lengths.len() - counts[0];
        let mut nextCodes = [0; _HuffmanTable::LONGEST + 1];
        let mut left = 1i32;
        let mut code = 0;
        for length in 1..=_HuffmanTable::LONGEST {
            nextCodes[length] = code;
            code = (code + counts[length] as u32) << 1;
            left = left * 2 - counts[length] as i32;
            if left < 0 {
                return false;
            }
        }
        let isLoneCode = tableType == _HuffmanTableType::Data && codes == 1 && counts[1] == 1;
        if left > 0 && codes > 0 && !isLoneCode {
            return false;
        }

        // A group without a code has one bit: zlib takes the code of the lengths
        // without symbols as the length 0
        let missing = if tableType == _HuffmanTableType::CodeLengths {
            0
        } else {
            _HuffmanTable::NO_SYMBOL
        };
        let rootSize = 1 << _HuffmanTable::ROOT_BITS;
        self.entries.clear();
        self.entries.resize(rootSize, missing << 4 | 1);
        // The bits of each code, and the longest code with each first bits
        let mut reversedCodes = [0u16; 288];
        let mut longest = [0; 1 << _HuffmanTable::ROOT_BITS];
        for (symbol, &length) in lengths.iter().enumerate().filter(|&(_, &length)| length > 0) {
            let next = &mut nextCodes[usize::from(length)];
            // The codes begin with their highest bit, and the other numbers of the
            // data with the lowest one
            let reversed = (*next as u16).reverse_bits() >> (16 - length);
            *next += 1;
            reversedCodes[symbol] = reversed;
            let root = &mut longest[usize::from(reversed) % rootSize];
            *root = length.max(*root);
        }
        for (symbol, &length) in lengths.iter().enumerate().filter(|&(_, &length)| length > 0) {
            let length = usize::from(length);
            let reversed = usize::from(reversedCodes[symbol]);
            let entry = (symbol << 4 | length) as u32;
            if length <= _HuffmanTable::ROOT_BITS {
                for place in (reversed..rootSize).step_by(1 << length) {
                    self.entries[place] = entry;
                }
                continue;
            }
            let root = reversed % rootSize;
            let partBits = usize::from(longest[root]) - _HuffmanTable::ROOT_BITS;
            if self.entries[root] & LINK == 0 {
                self.entries[root] = LINK | (self.entries.len() << 4 | partBits) as u32;
                self.entries.resize(self.entries.len() + (1 << partBits), 0);
            }
            let part = ((self.entries[root] & !LINK) >> 4) as usize;
            let first = reversed >> _HuffmanTable::ROOT_BITS;
            for place in (first..1 << partBits).step_by(1 << (length - _HuffmanTable::ROOT_BITS)) {
                self.entries[part + place] = entry;
            }
        }
        true
    }
}
