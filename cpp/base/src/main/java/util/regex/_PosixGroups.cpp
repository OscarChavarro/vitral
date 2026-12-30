#include "java/util/ArrayList.txx"
#include "java/util/regex/_PosixGroups.h"

namespace java {
namespace util {
namespace regex {

_PosixGroups::_PosixGroups(int numberOfGroups) : places((long)numberOfGroups + 1), accepted()
{
    for ( int i = 0; i <= numberOfGroups; i++ ) {
        places.add(_PosixMatch());
    }
    accepted = places;
}

void
_PosixGroups::update(const _PosixState &state, int position)
{
    if ( state.getNodeType() == _PosixNodeType::OpenGroup ) {
        places.set(state.getValue(), _PosixMatch(position, -1));
    }
    else if ( state.getNodeType() == _PosixNodeType::CloseGroup ) {
        const int group = state.getValue();
        if ( places.get(group).getBegin() < position ) {
            places.get(group).setEnd(position);
            accepted = places;
        }
        else if ( state.isOptional() && accepted.get(group).getBegin() != -1 ) {
            // An empty repetition after other ones, as in `(a?)*`, does not
            // count, nor the groups inside it
            places = accepted;
        }
        else {
            places.get(group).setEnd(position);
        }
    }
}

bool
_PosixGroups::equals(const _PosixGroups &other) const
{
    return places.equals(other.places) && accepted.equals(other.accepted);
}

int
_PosixGroups::hashCode() const
{
    unsigned int hash = 0;
    for ( long i = 0; i < places.size(); i++ ) {
        hash = 31 * hash + (unsigned int)places.get(i).getBegin();
        hash = 31 * hash + (unsigned int)places.get(i).getEnd();
        hash = 31 * hash + (unsigned int)accepted.get(i).getBegin();
        hash = 31 * hash + (unsigned int)accepted.get(i).getEnd();
    }
    return (int)hash;
}

}
}
}
