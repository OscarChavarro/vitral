#include <cstring>

#include "java/util/ArrayList.txx"
#include "java/util/HashSet.h"
#include "java/util/regex/_PosixSearch.h"

namespace java {
namespace util {
namespace regex {

_PosixSearch::_PosixSearch(const _PosixExpression *expressionRef, const char *textRef, int length,
                           bool isLineStart) :
    expressionRef(expressionRef), textRef(textRef), length(length), lineStart(isLineStart), visits(), step(0)
{
}

bool
_PosixSearch::isWordAt(int position) const
{
    return position >= 0 && position < length && _CharacterSet::isWordCharacter(getCharacter(position));
}

bool
_PosixSearch::satisfies(_Anchor anchor, int position) const
{
    const bool isWordBefore = isWordAt(position - 1);
    const bool isWordAfter = isWordAt(position);
    switch ( anchor ) {
      case _Anchor::LineFirst:
        return position == 0 && lineStart;
      case _Anchor::BufferFirst:
        return position == 0;
      case _Anchor::WordFirst:
        return !isWordBefore && isWordAfter;
      case _Anchor::WordLast:
        return isWordBefore && !isWordAfter;
      case _Anchor::InsideWord:
        return isWordBefore && isWordAfter;
      case _Anchor::InsideNotWord:
        return !isWordBefore && !isWordAfter;
      default:
        return position == length;
    }
}

bool
_PosixSearch::canLeave(const _PosixState &state, int position) const
{
    if ( state.getNodeType() == _PosixNodeType::Anchor ) {
        return satisfies((_Anchor)state.getValue(), position);
    }
    return state.getNodeType() != _PosixNodeType::Character && state.getNodeType() != _PosixNodeType::End;
}

bool
_PosixSearch::find(java::ArrayList<_PosixMatch> &groups)
{
    java::ArrayList<_PosixMatch> places;
    for ( int begin = 0; begin <= length; begin++ ) {
        if ( !expressionRef->canBeEmpty() &&
             (begin == length || !expressionRef->canStartWith(getCharacter(begin))) ) {
            continue;
        }
        int end;
        if ( expressionRef->hasBackReferences() ) {
            end = tryPaths(begin, places);
        }
        else {
            end = findEnd(begin, length, nullptr);
            if ( end >= 0 ) {
                findGroups(begin, end, places);
            }
        }
        if ( end >= 0 ) {
            places.set(0, _PosixMatch(begin, end));
            groups = places;
            return true;
        }
    }
    return false;
}

int
_PosixSearch::findEnd(int begin, int limit, _PosixStateLog *logRef)
{
    while ( visits.size() < expressionRef->getNumberOfStates() ) {
        visits.add(0);
    }
    int end = -1;
    int current = 0;
    pending[0].clear();
    pending[0].add(expressionRef->getStart());
    for ( int position = begin; position <= limit; position++ ) {
        java::ArrayList<int> &states = pending[current];
        java::ArrayList<int> &nextStates = pending[1 - current];
        nextStates.clear();
        step++;
        while ( !states.isEmpty() ) {
            const int index = states.remove(states.size() - 1);
            if ( visits.get(index) == step ) {
                continue;
            }
            visits.set(index, step);
            if ( logRef != nullptr ) {
                logRef->add(position - begin, index);
            }
            const _PosixState &state = expressionRef->getState(index);
            if ( state.getNodeType() == _PosixNodeType::End ) {
                end = position;
            }
            else if ( state.getNodeType() == _PosixNodeType::Character ) {
                if ( position < length && expressionRef->accepts(state, getCharacter(position)) ) {
                    nextStates.add(state.getNext());
                }
            }
            else if ( canLeave(state, position) ) {
                states.add(state.getNext());
                if ( state.getOtherNext() != _PosixState::NONE ) {
                    states.add(state.getOtherNext());
                }
            }
        }
        if ( nextStates.isEmpty() ) {
            break;
        }
        current = 1 - current;
    }
    return end;
}

void
_PosixSearch::findGroups(int begin, int end, java::ArrayList<_PosixMatch> &places)
{
    _PosixGroups groups(expressionRef->getNumberOfGroups());
    if ( expressionRef->getNumberOfGroups() == 0 ) {
        places = groups.getPlaces();
        return;
    }
    _PosixStateLog log(expressionRef->getNumberOfStates(), end - begin + 1);
    findEnd(begin, end, &log);
    keepUsefulStates(begin, end, log);

    // For each state without characters, the last position where it was visited
    java::ArrayList<int> positions;
    for ( int i = 0; i < expressionRef->getNumberOfStates(); i++ ) {
        positions.add(-1);
    }
    // The number of them since the last character
    long numberOfVisited = 0;
    // The states that go on, when the preferred ones do not
    java::ArrayList<int> exit;
    int position = begin;
    int index = expressionRef->getStart();
    while ( true ) {
        const _PosixState &state = expressionRef->getState(index);
        groups.update(state, position);
        if ( state.getNodeType() == _PosixNodeType::End ) {
            break;
        }
        if ( state.getNodeType() == _PosixNodeType::Character ) {
            position++;
            numberOfVisited = 0;
            index = state.getNext();
            continue;
        }
        positions.set(index, position);
        numberOfVisited++;
        if ( numberOfVisited == 2L * expressionRef->getNumberOfStates() ) {
            findExit(index, position - begin, log, exit);
        }
        if ( !exit.isEmpty() ) {
            index = exit.remove(exit.size() - 1);
            continue;
        }
        const bool isNextUseful = log.contains(position - begin, state.getNext());
        const bool isOtherUseful = state.getOtherNext() != _PosixState::NONE &&
            log.contains(position - begin, state.getOtherNext());
        // Not again to an empty repetition, as in `(a*)*`
        if ( isOtherUseful && (!isNextUseful || positions.get(state.getNext()) == position) ) {
            index = state.getOtherNext();
        }
        else if ( isNextUseful ) {
            index = state.getNext();
        }
        else {
            break;
        }
    }
    places = groups.getPlaces();
}

void
_PosixSearch::findExit(int from, int position, const _PosixStateLog &log, java::ArrayList<int> &exit) const
{
    java::ArrayList<int> previous;
    for ( int i = 0; i < expressionRef->getNumberOfStates(); i++ ) {
        previous.add(_PosixState::NONE);
    }
    exit.clear();
    java::ArrayList<int> found;
    found.add(from);
    for ( long visited = 0; visited < found.size(); visited++ ) {
        int current = found.get(visited);
        const _PosixState &state = expressionRef->getState(current);
        if ( state.getNodeType() == _PosixNodeType::Character || state.getNodeType() == _PosixNodeType::End ) {
            while ( current != from ) {
                exit.add(current);
                current = previous.get(current);
            }
            return;
        }
        int next = state.getNext();
        for ( int choice = 0; choice < 2; choice++ ) {
            if ( next != _PosixState::NONE && next != from && log.contains(position, next) &&
                 previous.get(next) == _PosixState::NONE ) {
                previous.set(next, current);
                found.add(next);
            }
            next = state.getOtherNext();
        }
    }
}

void
_PosixSearch::keepUsefulStates(int begin, int end, _PosixStateLog &log)
{
    const int numberOfStates = expressionRef->getNumberOfStates();
    java::ArrayList<int> &states = pending[0];
    int index;
    for ( int position = end; position >= begin; position-- ) {
        const int relative = position - begin;
        states.clear();
        step++;
        for ( index = 0; index < numberOfStates; index++ ) {
            if ( !log.contains(relative, index) ) {
                continue;
            }
            visits.set(index, step);
            const _PosixState &state = expressionRef->getState(index);
            if ( position == end ) {
                if ( state.getNodeType() == _PosixNodeType::End ) {
                    states.add(index);
                }
            }
            else if ( state.getNodeType() == _PosixNodeType::Character &&
                      expressionRef->accepts(state, getCharacter(position)) &&
                      log.contains(relative + 1, state.getNext()) ) {
                states.add(index);
            }
        }
        log.clear(relative);
        while ( !states.isEmpty() ) {
            index = states.remove(states.size() - 1);
            if ( !log.add(relative, index) ) {
                continue;
            }
            for ( int i = 0; i < expressionRef->getNumberOfSources(index); i++ ) {
                const int source = expressionRef->getSource(index, i);
                if ( visits.get(source) == step && canLeave(expressionRef->getState(source), position) ) {
                    states.add(source);
                }
            }
        }
    }
}

bool
_PosixSearch::advance(const _PosixState &state, _PosixPath &path) const
{
    const int position = path.getPosition();
    if ( state.getNodeType() == _PosixNodeType::Character ) {
        if ( position >= length || !expressionRef->accepts(state, getCharacter(position)) ) {
            return false;
        }
        path.setPosition(position + 1);
        return true;
    }
    if ( state.getNodeType() == _PosixNodeType::BackReference ) {
        const _PosixMatch &place = path.getGroups().getPlaces().get(state.getValue());
        if ( place.getBegin() < 0 || place.getEnd() < 0 ) {
            return false;
        }
        const int size = place.getEnd() - place.getBegin();
        if ( size > length - position ||
             std::memcmp(textRef + place.getBegin(), textRef + position, (std::size_t)size) != 0 ) {
            return false;
        }
        path.setPosition(position + size);
        return true;
    }
    return canLeave(state, position);
}

bool
_PosixSearch::canPathsMeet(int index) const
{
    if ( index == expressionRef->getStart() || expressionRef->getNumberOfSources(index) != 1 ) {
        return true;
    }
    // The states of the groups forget the previous place of the group
    const _PosixNodeType source = expressionRef->getState(expressionRef->getSource(index, 0)).getNodeType();
    return source == _PosixNodeType::OpenGroup || source == _PosixNodeType::CloseGroup;
}

int
_PosixSearch::tryPaths(int begin, java::ArrayList<_PosixMatch> &places) const
{
    int end = -1;
    // The paths that were tried, only at the states where they can meet
    java::HashSet<_PosixPath> tried;
    java::ArrayList<_PosixPath> paths;
    paths.add(_PosixPath(expressionRef->getStart(), begin, _PosixGroups(expressionRef->getNumberOfGroups())));
    while ( !paths.isEmpty() ) {
        _PosixPath path(paths.remove(paths.size() - 1));
        if ( canPathsMeet(path.getState()) && !tried.add(path) ) {
            continue;
        }
        const _PosixState &state = expressionRef->getState(path.getState());
        path.getGroups().update(state, path.getPosition());
        if ( state.getNodeType() == _PosixNodeType::End ) {
            if ( path.getPosition() > end ) {
                end = path.getPosition();
                places = path.getGroups().getPlaces();
            }
            continue;
        }
        if ( !advance(state, path) ) {
            continue;
        }
        // The preferred one is the next one to be tried
        if ( state.getOtherNext() != _PosixState::NONE ) {
            paths.add(_PosixPath(state.getOtherNext(), path.getPosition(), path.getGroups()));
        }
        paths.add(_PosixPath(state.getNext(), path.getPosition(), path.getGroups()));
    }
    return end;
}

}
}
}
