use crate::java::util::regex::{_Anchor, _CharacterSet, _PosixNodeType, _PosixTree, _isWordCharacter};

/// A piece of an expression, out of the brackets.
#[derive(Clone, Copy, PartialEq)]
enum Token {
    Character(u8),
    Set(_CharacterSet),
    Anchor(_Anchor),
    /// `\b`
    WordBorder,
    /// `\B`
    NotWordBorder,
    BackReference(usize),
    Period,
    Alternative,
    Asterisk,
    Plus,
    Question,
    OpenInterval,
    CloseInterval,
    OpenGroup,
    CloseGroup,
    OpenBracket,
    /// A backslash at the end
    Backslash,
    End,
}

/// A piece of a bracket expression.
#[derive(Clone, Copy, PartialEq)]
enum BracketToken {
    Character(u8),
    /// `[.`, `[=` or `[:`: its second character
    OpenSymbol(u8),
    Range,
    Close,
    End,
}

/// An element of a bracket expression.
enum BracketElement {
    Character(u8),
    /// `[.x.]`
    CollatingSymbol(Vec<u8>),
    /// `[=x=]`
    EquivalenceClass(Vec<u8>),
    /// `[:x:]`
    CharacterClass(Vec<u8>),
}

// The messages of `regerror`
const WRONG_EXPRESSION: &str = "Invalid regular expression";
const WRONG_COLLATION: &str = "Invalid collation character";
const WRONG_CLASS: &str = "Invalid character class name";
const TRAILING_BACKSLASH: &str = "Trailing backslash";
const WRONG_REFERENCE: &str = "Invalid back reference";
const UNMATCHED_BRACKET: &str = "Unmatched [, [^, [:, [., or [=";
const UNMATCHED_PARENTHESIS: &str = "Unmatched ( or \\(";
const UNMATCHED_BRACE: &str = "Unmatched \\{";
const WRONG_INTERVAL: &str = "Invalid content of \\{\\}";
const WRONG_RANGE: &str = "Invalid range end";
const TOO_MUCH_MEMORY: &str = "Memory exhausted";
const WRONG_REPETITION: &str = "Invalid preceding regular expression";
const TOO_BIG: &str = "Regular expression too big";

/// The largest number of an interval
const MAXIMUM_REPETITIONS: i32 = 0x7FFF;
/// The longest name of a class, with its end
const NAME_SIZE: usize = 32;
const MAXIMUM_DEPTH: usize = 1000;

/// Reads a POSIX extended regular expression (internal to `_PosixExpression`), with
/// the syntax that the C library of GNU gives to `REG_EXTENDED`: also `\w`, `\s`,
/// `\b`, `\<`, `\>` and the back references. The errors are its messages.
pub struct _PosixParser<'a> {
    regex: &'a [u8],
    position: usize,
    token: Token,
    tree: _PosixTree,
    /// Whether each group, from 1 to 9, was closed
    completedGroups: [bool; 10],
}

type Result<T> = std::result::Result<T, &'static str>;

impl<'a> _PosixParser<'a> {
    pub fn parse(regex: &'a [u8]) -> Result<_PosixTree> {
        let mut parser = _PosixParser {
            regex,
            position: 0,
            token: Token::End,
            tree: _PosixTree::new(),
            completedGroups: [false; 10],
        };
        parser.fetchToken();
        let expression = parser.parseExpression(0)?;
        let end = parser.tree.add(_PosixNodeType::End, None, None);
        parser.tree.root = parser.concatenate(expression, Some(end)).unwrap_or(end);
        Ok(parser.tree)
    }

    fn peek(&self, distance: usize) -> Option<u8> {
        self.regex.get(self.position + distance).copied()
    }

    fn fetchToken(&mut self) {
        let Some(c) = self.peek(0) else {
            self.token = Token::End;
            return;
        };
        self.position += 1;
        self.token = match c {
            b'\\' => match self.peek(0) {
                Some(escaped) => {
                    self.position += 1;
                    escapedToken(escaped)
                }
                None => Token::Backslash,
            },
            b'|' => Token::Alternative,
            b'*' => Token::Asterisk,
            b'+' => Token::Plus,
            b'?' => Token::Question,
            b'{' => Token::OpenInterval,
            b'}' => Token::CloseInterval,
            b'(' => Token::OpenGroup,
            b')' => Token::CloseGroup,
            b'[' => Token::OpenBracket,
            b'.' => Token::Period,
            b'^' => Token::Anchor(_Anchor::LineFirst),
            b'$' => Token::Anchor(_Anchor::LineLast),
            _ => Token::Character(c),
        };
    }

    fn concatenate(&mut self, left: Option<usize>, right: Option<usize>) -> Option<usize> {
        if left.is_some() && right.is_some() {
            Some(self.tree.add(_PosixNodeType::Concatenation, left, right))
        } else {
            left.or(right)
        }
    }

    /// True at the end of a branch. Out of the groups, `)` is a normal character.
    fn isAtEnd(&self, depth: usize) -> bool {
        self.token == Token::Alternative || self.isAtLastEnd(depth)
    }

    fn isAtLastEnd(&self, depth: usize) -> bool {
        self.token == Token::End || (depth > 0 && self.token == Token::CloseGroup)
    }

    /// Branches separated by `|`; each one can be empty.
    fn parseExpression(&mut self, depth: usize) -> Result<Option<usize>> {
        if depth > MAXIMUM_DEPTH {
            return Err(TOO_MUCH_MEMORY);
        }
        let groupsBefore = self.completedGroups;
        let mut tree = self.parseBranch(depth)?;
        while self.token == Token::Alternative {
            self.fetchToken();
            let mut branch = None;
            if !self.isAtEnd(depth) {
                // A branch does not see the groups of the other ones
                let groupsOfOthers = std::mem::replace(&mut self.completedGroups, groupsBefore);
                branch = self.parseBranch(depth)?;
                for (isCompleted, wasCompleted) in self.completedGroups.iter_mut().zip(groupsOfOthers) {
                    *isCompleted |= wasCompleted;
                }
            }
            tree = Some(self.tree.add(_PosixNodeType::Alternative, tree, branch));
        }
        Ok(tree)
    }

    fn parseBranch(&mut self, depth: usize) -> Result<Option<usize>> {
        let mut tree = self.parsePiece(depth)?;
        while !self.isAtEnd(depth) {
            let piece = self.parsePiece(depth)?;
            tree = self.concatenate(tree, piece);
        }
        Ok(tree)
    }

    /// A character, a set, a group or an anchor, with its repetitions.
    fn parsePiece(&mut self, depth: usize) -> Result<Option<usize>> {
        let nodeType = match self.token {
            Token::Character(c) => characterNode(c),
            Token::CloseGroup => characterNode(b')'),
            Token::CloseInterval => characterNode(b'}'),
            Token::Set(set) => _PosixNodeType::Character(set),
            Token::Period => _PosixNodeType::Character(_CharacterSet::ALL),
            Token::OpenBracket => _PosixNodeType::Character(self.parseBracket()?),
            Token::OpenGroup => {
                let group = self.parseGroup(depth + 1)?;
                return self.parseRepetitions(Some(group));
            }
            Token::BackReference(group) => {
                if !self.completedGroups[group] {
                    return Err(WRONG_REFERENCE);
                }
                self.tree.hasBackReferences = true;
                _PosixNodeType::BackReference(group)
            }
            Token::OpenInterval | Token::Asterisk | Token::Plus | Token::Question => return Err(WRONG_REPETITION),
            Token::Anchor(anchor) => {
                // An anchor can not have repetitions
                let node = self.tree.add(_PosixNodeType::Anchor(anchor), None, None);
                self.fetchToken();
                return Ok(Some(node));
            }
            Token::WordBorder => return Ok(Some(self.addEither(_Anchor::WordFirst, _Anchor::WordLast))),
            Token::NotWordBorder => {
                return Ok(Some(self.addEither(_Anchor::InsideWord, _Anchor::InsideNotWord)));
            }
            Token::Alternative | Token::End => return Ok(None),
            Token::Backslash => return Err(TRAILING_BACKSLASH),
        };
        let node = self.tree.add(nodeType, None, None);
        self.parseRepetitions(Some(node))
    }

    fn addEither(&mut self, first: _Anchor, second: _Anchor) -> usize {
        let left = self.tree.add(_PosixNodeType::Anchor(first), None, None);
        let right = self.tree.add(_PosixNodeType::Anchor(second), None, None);
        self.fetchToken();
        self.tree.add(_PosixNodeType::Alternative, Some(left), Some(right))
    }

    /// A group, that can be empty. The token of its end is not taken yet.
    fn parseGroup(&mut self, depth: usize) -> Result<usize> {
        self.tree.numberOfGroups += 1;
        let group = self.tree.numberOfGroups;
        self.fetchToken();
        let mut body = None;
        if self.token != Token::CloseGroup {
            body = self.parseExpression(depth)?;
            if self.token != Token::CloseGroup {
                return Err(UNMATCHED_PARENTHESIS);
            }
        }
        if group < self.completedGroups.len() {
            self.completedGroups[group] = true;
        }
        Ok(self.tree.add(_PosixNodeType::Group(group, false), body, None))
    }

    /// The repetitions after a piece, whose last token is the current one.
    fn parseRepetitions(&mut self, mut piece: Option<usize>) -> Result<Option<usize>> {
        self.fetchToken();
        loop {
            let (minimum, maximum) = match self.token {
                Token::Asterisk => (0, None),
                Token::Plus => (1, None),
                Token::Question => (0, Some(1)),
                Token::OpenInterval => self.parseInterval()?,
                _ => return Ok(piece),
            };
            self.fetchToken();
            if let Some(element) = piece {
                piece = self.repeat(element, minimum, maximum).ok_or(TOO_MUCH_MEMORY)?;
            }
        }
    }

    /// `{n}`, `{n,}`, `{,m}` or `{n,m}`: its two numbers.
    fn parseInterval(&mut self) -> Result<(i32, Option<i32>)> {
        let minimum = match self.fetchNumber()? {
            Some(number) => number,
            None if self.token == Token::Character(b',') => 0,
            None => return Err(WRONG_INTERVAL),
        };
        let maximum = if self.token == Token::CloseInterval {
            Some(minimum)
        } else {
            self.fetchNumber()?
        };
        if self.token != Token::CloseInterval || maximum.is_some_and(|maximum| minimum > maximum) {
            return Err(WRONG_INTERVAL);
        }
        if maximum.unwrap_or(minimum) > MAXIMUM_REPETITIONS {
            return Err(TOO_BIG);
        }
        Ok((minimum, maximum))
    }

    /// The number up to a comma or the end of the interval, or `None` without
    /// digits.
    fn fetchNumber(&mut self) -> Result<Option<i32>> {
        let mut number = None;
        let mut isWrong = false;
        loop {
            self.fetchToken();
            match self.token {
                Token::End => return Err(UNMATCHED_BRACE),
                Token::CloseInterval | Token::Character(b',') => break,
                Token::Character(digit @ b'0'..=b'9') => {
                    let value = number.unwrap_or(0) * 10 + i32::from(digit - b'0');
                    number = Some(value.min(MAXIMUM_REPETITIONS + 1));
                }
                _ => isWrong = true,
            }
        }
        if isWrong { Err(WRONG_INTERVAL) } else { Ok(number) }
    }

    /// `e{n,m}` is `e...e(e(e...)?)?`, and `e{n,}` is `e...ee*`. The result has no
    /// node for `e{0}`; the outer `None` is for too many nodes.
    fn repeat(&mut self, element: usize, minimum: i32, maximum: Option<i32>) -> Option<Option<usize>> {
        if maximum == Some(0) {
            return Some(None);
        }
        let mut element = element;
        let mut before = None;
        if minimum > 0 {
            let mut tree = element;
            for _ in 1..minimum {
                element = self.tree.duplicate(element)?;
                tree = self.tree.add(_PosixNodeType::Concatenation, Some(tree), Some(element));
            }
            before = Some(tree);
            if maximum == Some(minimum) {
                return Some(before);
            }
            element = self.tree.duplicate(element)?;
        }
        self.tree.markOptional(element);
        let nodeType = if maximum.is_some() {
            _PosixNodeType::Alternative
        } else {
            _PosixNodeType::Asterisk
        };
        let mut tree = self.tree.add(nodeType, Some(element), None);
        for _ in minimum + 1..maximum.unwrap_or(0) {
            element = self.tree.duplicate(element)?;
            tree = self.tree.add(_PosixNodeType::Concatenation, Some(tree), Some(element));
            tree = self.tree.add(_PosixNodeType::Alternative, Some(tree), None);
        }
        Some(self.concatenate(before, Some(tree)))
    }

    /// The next piece of a bracket expression and its length; it is not taken.
    fn peekBracketToken(&mut self) -> (BracketToken, usize) {
        let Some(c) = self.peek(0) else {
            return (BracketToken::End, 0);
        };
        match (c, self.peek(1)) {
            (b'[', Some(delimiter @ (b'.' | b'=' | b':'))) => (BracketToken::OpenSymbol(delimiter), 2),
            (b']', _) => (BracketToken::Close, 1),
            (b'-', _) => (BracketToken::Range, 1),
            _ => (BracketToken::Character(c), 1),
        }
    }

    /// The set of a bracket expression, after its first character. Takes also its
    /// end.
    fn parseBracket(&mut self) -> Result<_CharacterSet> {
        let mut set = _CharacterSet::EMPTY;
        let isComplement = self.peek(0) == Some(b'^');
        if isComplement {
            self.position += 1;
        }
        let (mut token, mut length) = self.peekBracketToken();
        if token == BracketToken::End {
            return Err(WRONG_EXPRESSION);
        }
        if token == BracketToken::Close {
            // The first one is a normal character
            token = BracketToken::Character(b']');
        }
        let mut isFirst = true;
        while token != BracketToken::Close {
            if token == BracketToken::End {
                return Err(UNMATCHED_BRACKET);
            }
            let start = self.parseBracketElement(token, length, isFirst)?;
            isFirst = false;
            (token, length) = self.peekBracketToken();
            let canStartRange = matches!(start, BracketElement::Character(_) | BracketElement::CollatingSymbol(_));
            if canStartRange && token == BracketToken::End {
                return Err(UNMATCHED_BRACKET);
            }
            if !canStartRange || token != BracketToken::Range {
                addElement(&mut set, &start)?;
                continue;
            }
            self.position += length;
            let (next, nextLength) = self.peekBracketToken();
            if next == BracketToken::End {
                return Err(UNMATCHED_BRACKET);
            }
            if next == BracketToken::Close {
                // The last hyphen is a normal character
                self.position -= length;
                token = BracketToken::Character(b'-');
                addElement(&mut set, &start)?;
                continue;
            }
            let end = self.parseBracketElement(next, nextLength, true)?;
            (token, length) = self.peekBracketToken();
            addRange(&mut set, &start, &end)?;
        }
        self.position += length;
        Ok(if isComplement { set.complement() } else { set })
    }

    /// `acceptsHyphen`: false to accept a hyphen only at the end.
    fn parseBracketElement(
        &mut self,
        token: BracketToken,
        length: usize,
        acceptsHyphen: bool,
    ) -> Result<BracketElement> {
        self.position += length;
        match token {
            BracketToken::OpenSymbol(delimiter) => self.parseBracketSymbol(delimiter),
            BracketToken::Character(c) => Ok(BracketElement::Character(c)),
            _ => {
                if !acceptsHyphen && self.peekBracketToken().0 != BracketToken::Close {
                    return Err(WRONG_RANGE);
                }
                Ok(BracketElement::Character(b'-'))
            }
        }
    }

    /// The name up to its delimiter and `]`.
    fn parseBracketSymbol(&mut self, delimiter: u8) -> Result<BracketElement> {
        let mut name = Vec::new();
        loop {
            let (Some(c), Some(next)) = (self.peek(0), self.peek(1)) else {
                return Err(UNMATCHED_BRACKET);
            };
            if name.len() >= NAME_SIZE {
                return Err(UNMATCHED_BRACKET);
            }
            self.position += 1;
            if c == delimiter && next == b']' {
                break;
            }
            name.push(c);
        }
        self.position += 1;
        Ok(match delimiter {
            b'.' => BracketElement::CollatingSymbol(name),
            b'=' => BracketElement::EquivalenceClass(name),
            _ => BracketElement::CharacterClass(name),
        })
    }
}

fn characterNode(character: u8) -> _PosixNodeType {
    let mut set = _CharacterSet::EMPTY;
    set.add(character);
    _PosixNodeType::Character(set)
}

/// The token of a character after a backslash.
fn escapedToken(escaped: u8) -> Token {
    let words = _CharacterSet::of(_isWordCharacter);
    match escaped {
        b'1'..=b'9' => Token::BackReference(usize::from(escaped - b'0')),
        b'<' => Token::Anchor(_Anchor::WordFirst),
        b'>' => Token::Anchor(_Anchor::WordLast),
        b'b' => Token::WordBorder,
        b'B' => Token::NotWordBorder,
        b'`' => Token::Anchor(_Anchor::BufferFirst),
        b'\'' => Token::Anchor(_Anchor::BufferLast),
        b'w' => Token::Set(words),
        b'W' => Token::Set(words.complement()),
        b's' => Token::Set(_CharacterSet::of(isSpace)),
        b'S' => Token::Set(_CharacterSet::of(isSpace).complement()),
        _ => Token::Character(escaped),
    }
}

fn isSpace(c: u8) -> bool {
    matches!(c, b' ' | b'\t'..=b'\r')
}

/// The only character of a name.
fn characterOf(name: &[u8]) -> Result<u8> {
    match name {
        [character] => Ok(*character),
        _ => Err(WRONG_COLLATION),
    }
}

fn addElement(set: &mut _CharacterSet, element: &BracketElement) -> Result<()> {
    match element {
        BracketElement::Character(character) => set.add(*character),
        BracketElement::CollatingSymbol(name) | BracketElement::EquivalenceClass(name) => {
            set.add(characterOf(name)?);
        }
        BracketElement::CharacterClass(name) => set.addAll(&characterClass(name)?),
    }
    Ok(())
}

fn addRange(set: &mut _CharacterSet, start: &BracketElement, end: &BracketElement) -> Result<()> {
    let limitOf = |element: &BracketElement| match element {
        BracketElement::Character(character) => Ok(*character),
        BracketElement::CollatingSymbol(name) => characterOf(name),
        _ => Err(WRONG_RANGE),
    };
    // A class is an error before the ones of the names
    if matches!(
        end,
        BracketElement::EquivalenceClass(_) | BracketElement::CharacterClass(_)
    ) {
        return Err(WRONG_RANGE);
    }
    let (first, last) = (limitOf(start)?, limitOf(end)?);
    if first > last {
        return Err(WRONG_RANGE);
    }
    set.addAll(&_CharacterSet::of(|c| (first..=last).contains(&c)));
    Ok(())
}

fn characterClass(name: &[u8]) -> Result<_CharacterSet> {
    let isMember: fn(u8) -> bool = match name {
        b"alnum" => |c| c.is_ascii_alphanumeric(),
        b"alpha" => |c| c.is_ascii_alphabetic(),
        b"blank" => |c| matches!(c, b' ' | b'\t'),
        b"cntrl" => |c| c.is_ascii_control(),
        b"digit" => |c| c.is_ascii_digit(),
        b"graph" => |c| c.is_ascii_graphic(),
        b"lower" => |c| c.is_ascii_lowercase(),
        b"print" => |c| matches!(c, b' '..=b'~'),
        b"punct" => |c| c.is_ascii_punctuation(),
        b"space" => isSpace,
        b"upper" => |c| c.is_ascii_uppercase(),
        b"xdigit" => |c| c.is_ascii_hexdigit(),
        _ => return Err(WRONG_CLASS),
    };
    Ok(_CharacterSet::of(isMember))
}
