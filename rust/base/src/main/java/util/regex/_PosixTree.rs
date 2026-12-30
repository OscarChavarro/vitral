/// A set of characters, one bit for each one.
#[derive(Clone, Copy, PartialEq)]
pub struct _CharacterSet {
    bits: [u64; 4],
}

impl _CharacterSet {
    pub const EMPTY: _CharacterSet = _CharacterSet { bits: [0; 4] };
    pub const ALL: _CharacterSet = _CharacterSet { bits: [u64::MAX; 4] };

    pub fn of(isMember: impl Fn(u8) -> bool) -> _CharacterSet {
        let mut set = _CharacterSet::EMPTY;
        for character in 0..=u8::MAX {
            if isMember(character) {
                set.add(character);
            }
        }
        set
    }

    pub fn add(&mut self, character: u8) {
        self.bits[usize::from(character >> 6)] |= 1 << (character & 63);
    }

    pub fn addAll(&mut self, other: &_CharacterSet) {
        for (bits, otherBits) in self.bits.iter_mut().zip(other.bits) {
            *bits |= otherBits;
        }
    }

    pub fn contains(&self, character: u8) -> bool {
        self.bits[usize::from(character >> 6)] >> (character & 63) & 1 == 1
    }

    pub fn complement(&self) -> _CharacterSet {
        _CharacterSet {
            bits: self.bits.map(|bits| !bits),
        }
    }
}

/// Characters of the words for `\b`, `\<` and `\w`.
pub fn _isWordCharacter(character: u8) -> bool {
    character.is_ascii_alphanumeric() || character == b'_'
}

/// A condition on the place of the text, that takes no characters.
#[derive(Clone, Copy, PartialEq)]
pub enum _Anchor {
    /// `^`
    LineFirst,
    /// `$`
    LineLast,
    /// `` \` ``
    BufferFirst,
    /// `\'`
    BufferLast,
    /// `\<`
    WordFirst,
    /// `\>`
    WordLast,
    /// Half of `\B`
    InsideWord,
    /// The other half of `\B`
    InsideNotWord,
}

/// What a node of the tree of an expression is.
#[derive(Clone, Copy, PartialEq)]
pub enum _PosixNodeType {
    /// A character of a set
    Character(_CharacterSet),
    Anchor(_Anchor),
    /// The text of a group, from 1
    BackReference(usize),
    Concatenation,
    /// Without the right node, the left one is optional
    Alternative,
    /// Repetition from zero times
    Asterisk,
    /// A group, from 1, and whether it is optional
    Group(usize, bool),
    OpenGroup(usize),
    CloseGroup(usize, bool),
    End,
}

/// A node of the tree of an expression.
pub struct _PosixNode {
    pub nodeType: _PosixNodeType,
    pub left: Option<usize>,
    pub right: Option<usize>,
}

/// The tree of a POSIX expression: its nodes refer to each other by index.
pub struct _PosixTree {
    pub nodes: Vec<_PosixNode>,
    pub root: usize,
    pub numberOfGroups: usize,
    pub hasBackReferences: bool,
}

/// The nodes that the repetitions of an expression can make
const MAXIMUM_NODES: usize = 20_000_000;

impl _PosixTree {
    pub fn new() -> _PosixTree {
        _PosixTree {
            nodes: Vec::new(),
            root: 0,
            numberOfGroups: 0,
            hasBackReferences: false,
        }
    }

    pub fn add(&mut self, nodeType: _PosixNodeType, left: Option<usize>, right: Option<usize>) -> usize {
        self.nodes.push(_PosixNode { nodeType, left, right });
        self.nodes.len() - 1
    }

    /// The nodes from `root`, each one after the ones below it, from left to
    /// right.
    pub fn listFrom(&self, root: usize) -> Vec<usize> {
        // The reverse of: each node, the ones at its right, the ones at its left
        let mut pending = vec![root];
        let mut found = Vec::new();
        while let Some(index) = pending.pop() {
            found.push(index);
            let node = &self.nodes[index];
            pending.extend(node.left);
            pending.extend(node.right);
        }
        found.reverse();
        found
    }

    /// Copies the nodes from `root`. `None` when there are too many of them.
    pub fn duplicate(&mut self, root: usize) -> Option<usize> {
        let list = self.listFrom(root);
        if self.nodes.len() + list.len() > MAXIMUM_NODES {
            return None;
        }
        let mut copies = Vec::new();
        for index in list {
            let _PosixNode { nodeType, left, right } = self.nodes[index];
            // Only the group that `markOptional` marks is optional, not its copies
            let nodeType = match nodeType {
                _PosixNodeType::Group(group, _) => _PosixNodeType::Group(group, false),
                _ => nodeType,
            };
            let newRight = right.and_then(|_| copies.pop());
            let newLeft = left.and_then(|_| copies.pop());
            copies.push(self.add(nodeType, newLeft, newRight));
        }
        copies.pop()
    }

    /// When `root` is a group, marks as optional the nodes of this group.
    pub fn markOptional(&mut self, root: usize) {
        let _PosixNodeType::Group(group, _) = self.nodes[root].nodeType else {
            return;
        };
        for index in self.listFrom(root) {
            let node = &mut self.nodes[index];
            if matches!(node.nodeType, _PosixNodeType::Group(other, _) if other == group) {
                node.nodeType = _PosixNodeType::Group(group, true);
            }
        }
    }

    /// Changes each group into the sequence of its start, its contents and its
    /// end.
    pub fn lowerGroups(&mut self) {
        for index in 0..self.nodes.len() {
            let _PosixNodeType::Group(group, isOptional) = self.nodes[index].nodeType else {
                continue;
            };
            let open = self.add(_PosixNodeType::OpenGroup(group), None, None);
            let mut rest = self.add(_PosixNodeType::CloseGroup(group, isOptional), None, None);
            if let Some(body) = self.nodes[index].left {
                rest = self.add(_PosixNodeType::Concatenation, Some(body), Some(rest));
            }
            self.nodes[index] = _PosixNode {
                nodeType: _PosixNodeType::Concatenation,
                left: Some(open),
                right: Some(rest),
            };
        }
    }
}
