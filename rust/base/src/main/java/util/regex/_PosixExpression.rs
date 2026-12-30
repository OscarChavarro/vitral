use std::collections::{HashSet, VecDeque};

use crate::java::util::regex::{_Anchor, _CharacterSet, _PosixNodeType, _PosixParser, _isWordCharacter};

/// The place of a group in a text, or -1 when it did not take part in the match:
/// the `regmatch_t` of C.
#[derive(Clone, Copy, PartialEq, Eq, Hash)]
pub struct _PosixMatch {
    pub begin: i32,
    /// After the last character
    pub end: i32,
}

impl _PosixMatch {
    pub const NONE: _PosixMatch = _PosixMatch { begin: -1, end: -1 };
}

/// A state of the automaton of an expression.
struct State {
    nodeType: _PosixNodeType,
    /// The states that follow this one, from the most to the least preferred.
    /// Only the ones that take no characters have two.
    next: Vec<usize>,
}

/// A compiled POSIX extended regular expression, with the syntax, the messages and
/// the matches of `regcomp` and `regexec` of the C library of GNU in the locale
/// `C`, where a character is a byte.
///
/// The expression is an automaton. A match is the leftmost one, and the longest one
/// of these: all the states of the automaton advance together over the text. Then,
/// the places of the groups are the ones of the preferred path to that end, as
/// this library chooses it: the first alternative, and one more repetition before
/// none. That library does not end with some empty repetitions, as the ones of
/// `(a*()|b*)+`; here they do. Only an expression with back references tries the paths one by one.
pub struct _PosixExpression {
    states: Vec<State>,
    start: usize,
    numberOfGroups: usize,
    hasBackReferences: bool,
    /// The characters where a match can start, or `None` when it can be empty
    firstCharacters: Option<_CharacterSet>,
    /// For each state, the ones that go to it without taking characters
    sources: Vec<Vec<usize>>,
}

/// The text of a search.
struct Subject<'a> {
    text: &'a [u8],
    isLineStart: bool,
}

impl Subject<'_> {
    fn isWordAt(&self, position: Option<usize>) -> bool {
        position
            .and_then(|position| self.text.get(position))
            .is_some_and(|&c| _isWordCharacter(c))
    }

    fn satisfies(&self, anchor: _Anchor, position: usize) -> bool {
        let isWordBefore = self.isWordAt(position.checked_sub(1));
        let isWordAfter = self.isWordAt(Some(position));
        match anchor {
            _Anchor::LineFirst => position == 0 && self.isLineStart,
            _Anchor::BufferFirst => position == 0,
            _Anchor::LineLast | _Anchor::BufferLast => position == self.text.len(),
            _Anchor::WordFirst => !isWordBefore && isWordAfter,
            _Anchor::WordLast => isWordBefore && !isWordAfter,
            _Anchor::InsideWord => isWordBefore && isWordAfter,
            _Anchor::InsideNotWord => !isWordBefore && !isWordAfter,
        }
    }
}

/// The states where the automaton is at each position of the text, from the start
/// of a match: one bit for each state.
struct StateLog {
    wordsPerPosition: usize,
    words: Vec<u64>,
}

impl StateLog {
    fn new(numberOfStates: usize) -> StateLog {
        StateLog {
            wordsPerPosition: numberOfStates.div_ceil(64),
            words: Vec::new(),
        }
    }

    fn setLength(&mut self, positions: usize) {
        self.words.resize(positions * self.wordsPerPosition, 0);
    }

    fn contains(&self, position: usize, state: usize) -> bool {
        self.words[position * self.wordsPerPosition + state / 64] >> (state % 64) & 1 == 1
    }

    /// True when it was not there.
    fn add(&mut self, position: usize, state: usize) -> bool {
        let word = &mut self.words[position * self.wordsPerPosition + state / 64];
        let isNew = *word >> (state % 64) & 1 == 0;
        *word |= 1 << (state % 64);
        isNew
    }

    /// Takes out the states of a position.
    fn take(&mut self, position: usize) -> Vec<usize> {
        let mut states = Vec::new();
        let begin = position * self.wordsPerPosition;
        for i in 0..self.wordsPerPosition {
            let mut word = std::mem::take(&mut self.words[begin + i]);
            while word != 0 {
                states.push(i * 64 + word.trailing_zeros() as usize);
                word &= word - 1;
            }
        }
        states
    }
}

/// The groups found up to a state.
#[derive(Clone, PartialEq, Eq, Hash)]
struct Groups {
    places: Vec<_PosixMatch>,
    /// The ones after the last group that was not empty
    accepted: Vec<_PosixMatch>,
}

impl Groups {
    fn new(numberOfGroups: usize) -> Groups {
        let places = vec![_PosixMatch::NONE; numberOfGroups + 1];
        Groups {
            accepted: places.clone(),
            places,
        }
    }

    /// Changes them for a state at a position.
    fn update(&mut self, nodeType: _PosixNodeType, position: usize) {
        let position = position as i32;
        match nodeType {
            _PosixNodeType::OpenGroup(group) => {
                self.places[group] = _PosixMatch {
                    begin: position,
                    end: -1,
                };
            }
            _PosixNodeType::CloseGroup(group, isOptional) => {
                if self.places[group].begin < position {
                    self.places[group].end = position;
                    self.accepted.clone_from(&self.places);
                } else if isOptional && self.accepted[group].begin != -1 {
                    // An empty repetition after other ones, as in `(a?)*`, does not
                    // count, nor the groups inside it
                    self.places.clone_from(&self.accepted);
                } else {
                    self.places[group].end = position;
                }
            }
            _ => {}
        }
    }
}

/// A path that is not tried yet.
#[derive(Clone, PartialEq, Eq, Hash)]
struct Path {
    state: usize,
    position: usize,
    groups: Groups,
}

impl _PosixExpression {
    /// The error is the message of `regerror`.
    pub fn compile(regex: &[u8]) -> Result<_PosixExpression, &'static str> {
        let mut tree = _PosixParser::parse(regex)?;
        tree.lowerGroups();
        let list = tree.listFrom(tree.root);

        // The states, in the order of the nodes, and the first one of each node
        let mut states = Vec::new();
        let mut first = vec![0; tree.nodes.len()];
        for &index in &list {
            let node = &tree.nodes[index];
            if node.nodeType == _PosixNodeType::Concatenation {
                first[index] = node.left.map_or(0, |left| first[left]);
            } else {
                first[index] = states.len();
                states.push(State {
                    nodeType: node.nodeType,
                    next: Vec::new(),
                });
            }
        }

        // The state after each node, from the top
        let mut after = vec![0; tree.nodes.len()];
        for &index in list.iter().rev() {
            let node = &tree.nodes[index];
            let ownNext = after[index];
            let firstOf = |child: Option<usize>| child.map_or(ownNext, |child| first[child]);
            let left = firstOf(node.left);
            let right = firstOf(node.right);
            let nextOfLeft = match node.nodeType {
                _PosixNodeType::Concatenation => right,
                _PosixNodeType::Asterisk => first[index],
                _ => ownNext,
            };
            if let Some(child) = node.left {
                after[child] = nextOfLeft;
            }
            if let Some(child) = node.right {
                after[child] = ownNext;
            }
            match node.nodeType {
                _PosixNodeType::Concatenation | _PosixNodeType::End => {}
                _PosixNodeType::Asterisk | _PosixNodeType::Alternative => {
                    // The preferred one is the first one of the expression
                    let next = &mut states[first[index]].next;
                    next.push(left.min(right));
                    if left != right {
                        next.push(left.max(right));
                    }
                }
                _ => states[first[index]].next.push(ownNext),
            }
        }

        let mut expression = _PosixExpression {
            start: first[tree.root],
            numberOfGroups: tree.numberOfGroups,
            hasBackReferences: tree.hasBackReferences,
            firstCharacters: None,
            sources: vec![Vec::new(); states.len()],
            states,
        };
        for (index, state) in expression.states.iter().enumerate() {
            if !matches!(state.nodeType, _PosixNodeType::Character(_)) {
                for &next in &state.next {
                    expression.sources[next].push(index);
                }
            }
        }
        expression.firstCharacters = expression.findFirstCharacters();
        Ok(expression)
    }

    fn findFirstCharacters(&self) -> Option<_CharacterSet> {
        let mut characters = _CharacterSet::EMPTY;
        let mut found = vec![false; self.states.len()];
        let mut pending = vec![self.start];
        while let Some(index) = pending.pop() {
            if std::mem::replace(&mut found[index], true) {
                continue;
            }
            match self.states[index].nodeType {
                _PosixNodeType::Character(set) => characters.addAll(&set),
                _PosixNodeType::End | _PosixNodeType::BackReference(_) => return None,
                _ => pending.extend(&self.states[index].next),
            }
        }
        Some(characters)
    }

    /// The groups that the expression has, without the whole match.
    pub fn getNumberOfGroups(&self) -> usize {
        self.numberOfGroups
    }

    /// Looks for the first match. `isLineStart`: false when `^` does not match at the
    /// start of the text. `groups`: receives the whole match and the groups; it
    /// does not change without a match.
    pub fn execute(&self, text: &[u8], isLineStart: bool, groups: &mut [_PosixMatch]) -> bool {
        let subject = Subject { text, isLineStart };
        let mut log = StateLog::new(self.states.len());
        for begin in 0..=text.len() {
            if let Some(characters) = &self.firstCharacters
                && !text.get(begin).is_some_and(|&c| characters.contains(c))
            {
                continue;
            }
            let found = if self.hasBackReferences {
                self.tryPaths(&subject, begin)
            } else {
                self.findEnd(&subject, begin, &mut log)
                    .map(|end| (end, self.findGroups(&subject, begin, end, &mut log)))
            };
            if let Some((end, places)) = found {
                groups.copy_from_slice(&places);
                groups[0] = _PosixMatch {
                    begin: begin as i32,
                    end: end as i32,
                };
                return true;
            }
        }
        false
    }

    fn canLeave(&self, state: usize, subject: &Subject, position: usize) -> bool {
        match self.states[state].nodeType {
            _PosixNodeType::Anchor(anchor) => subject.satisfies(anchor, position),
            nodeType => !matches!(nodeType, _PosixNodeType::Character(_) | _PosixNodeType::End),
        }
    }

    /// The end of the longest match from `begin`. Writes in the log the states of
    /// each position.
    fn findEnd(&self, subject: &Subject, begin: usize, log: &mut StateLog) -> Option<usize> {
        let mut end = None;
        let mut current = vec![self.start];
        let mut next = Vec::new();
        log.words.clear();
        for position in begin..=subject.text.len() {
            log.setLength(position - begin + 1);
            let character = subject.text.get(position);
            while let Some(state) = current.pop() {
                if !log.add(position - begin, state) {
                    continue;
                }
                match self.states[state].nodeType {
                    _PosixNodeType::End => end = Some(position),
                    _PosixNodeType::Character(set) => {
                        if character.is_some_and(|&c| set.contains(c)) {
                            next.extend(&self.states[state].next);
                        }
                    }
                    _ => {
                        if self.canLeave(state, subject, position) {
                            current.extend(&self.states[state].next);
                        }
                    }
                }
            }
            if next.is_empty() {
                break;
            }
            std::mem::swap(&mut current, &mut next);
        }
        end
    }

    /// The groups of the match from `begin` to `end`, whose states are in the log.
    fn findGroups(&self, subject: &Subject, begin: usize, end: usize, log: &mut StateLog) -> Vec<_PosixMatch> {
        let mut groups = Groups::new(self.numberOfGroups);
        if self.numberOfGroups == 0 {
            return groups.places;
        }
        self.keepUsefulStates(subject, begin, end, log);

        let mut state = self.start;
        let mut position = begin;
        // The states without characters since the last character
        let mut visited: Vec<usize> = Vec::new();
        // The states that go on, when the preferred ones do not
        let mut exit: Vec<usize> = Vec::new();
        loop {
            let State { nodeType, next } = &self.states[state];
            groups.update(*nodeType, position);
            match nodeType {
                _PosixNodeType::End => return groups.places,
                _PosixNodeType::Character(_) => {
                    position += 1;
                    visited.clear();
                    state = next[0];
                    continue;
                }
                _ => {}
            }
            visited.push(state);
            if visited.len() == 2 * self.states.len() {
                exit = self.findExit(state, position - begin, log);
            }
            if let Some(next) = exit.pop() {
                state = next;
                continue;
            }
            let mut useful = next
                .iter()
                .copied()
                .filter(|&next| log.contains(position - begin, next));
            let Some(preferred) = useful.next() else {
                return groups.places;
            };
            // Not again to an empty repetition, as in `(a*)*`
            state = match useful.next() {
                Some(other) if visited.contains(&preferred) => other,
                _ => preferred,
            };
        }
    }

    /// The path, from its end, from a state to one that takes a character or is the
    /// end. It is for the empty repetitions of several alternatives, where the
    /// preferred states go round for ever.
    fn findExit(&self, state: usize, position: usize, log: &StateLog) -> Vec<usize> {
        let mut previous = vec![None; self.states.len()];
        let mut pending = VecDeque::from([state]);
        while let Some(current) = pending.pop_front() {
            if matches!(
                self.states[current].nodeType,
                _PosixNodeType::Character(_) | _PosixNodeType::End
            ) {
                return std::iter::successors(Some(current), |&index| previous[index])
                    .take_while(|&index| index != state)
                    .collect();
            }
            for &next in &self.states[current].next {
                if log.contains(position, next) && next != state && previous[next].is_none() {
                    previous[next] = Some(current);
                    pending.push_back(next);
                }
            }
        }
        Vec::new()
    }

    /// Leaves in the log only the states in a path to the end of the match.
    fn keepUsefulStates(&self, subject: &Subject, begin: usize, end: usize, log: &mut StateLog) {
        for position in (begin..=end).rev() {
            let relative = position - begin;
            let states = log.take(relative);
            let mut isReached = vec![false; self.states.len()];
            let mut pending = Vec::new();
            for state in states {
                isReached[state] = true;
                let isUseful = match self.states[state].nodeType {
                    _PosixNodeType::End => position == end,
                    _PosixNodeType::Character(set) => {
                        position < end
                            && set.contains(subject.text[position])
                            && log.contains(relative + 1, self.states[state].next[0])
                    }
                    _ => false,
                };
                if isUseful {
                    pending.push(state);
                }
            }
            while let Some(state) = pending.pop() {
                if log.add(relative, state) {
                    pending.extend(
                        self.sources[state]
                            .iter()
                            .filter(|&&source| isReached[source] && self.canLeave(source, subject, position)),
                    );
                }
            }
        }
    }

    /// The end and the groups of the longest match from `begin`: the first path to
    /// that end, of all of them.
    fn tryPaths(&self, subject: &Subject, begin: usize) -> Option<(usize, Vec<_PosixMatch>)> {
        let mut best: Option<(usize, Vec<_PosixMatch>)> = None;
        let mut visited = HashSet::new();
        let mut pending = vec![Path {
            state: self.start,
            position: begin,
            groups: Groups::new(self.numberOfGroups),
        }];
        while let Some(mut path) = pending.pop() {
            if !visited.insert(path.clone()) {
                continue;
            }
            let State { nodeType, next } = &self.states[path.state];
            path.groups.update(*nodeType, path.position);
            match nodeType {
                _PosixNodeType::End => {
                    if best.as_ref().is_none_or(|(end, _)| path.position > *end) {
                        best = Some((path.position, path.groups.places));
                    }
                    continue;
                }
                _PosixNodeType::Character(set) => {
                    if !subject.text.get(path.position).is_some_and(|&c| set.contains(c)) {
                        continue;
                    }
                    path.position += 1;
                }
                _PosixNodeType::BackReference(group) => {
                    let place = path.groups.places[*group];
                    if place.begin < 0 || place.end < 0 {
                        continue;
                    }
                    let part = &subject.text[place.begin as usize..place.end as usize];
                    if !subject.text[path.position..].starts_with(part) {
                        continue;
                    }
                    path.position += part.len();
                }
                _ => {
                    if !self.canLeave(path.state, subject, path.position) {
                        continue;
                    }
                }
            }
            for &state in next.iter().rev() {
                pending.push(Path { state, ..path.clone() });
            }
        }
        best
    }
}
