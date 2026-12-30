#ifndef __JAVA_POSIX_PARSER_LEVEL__
#define __JAVA_POSIX_PARSER_LEVEL__

#include "java/util/regex/_PosixNode.h"

namespace java {
namespace util {
namespace regex {

/**
What is read of a group that is not closed yet, or of the whole expression
(internal to `_PosixParser`). The nodes are indexes of a `_PosixTree`.
*/
class _PosixParserLevel final {
  private:
    int group;
    /// The groups, one bit for each one, that were closed before this one
    int groupsBefore;
    /// The groups that the previous alternatives closed
    int groupsOfAlternatives;
    bool inFirstAlternative;
    int alternatives;
    int branch;

  public:
    _PosixParserLevel() :
        group(0), groupsBefore(0), groupsOfAlternatives(0), inFirstAlternative(true),
        alternatives(_PosixNode::NONE), branch(_PosixNode::NONE)
    {
    }

    _PosixParserLevel(int group, int groupsBefore) :
        group(group), groupsBefore(groupsBefore), groupsOfAlternatives(0), inFirstAlternative(true),
        alternatives(_PosixNode::NONE), branch(_PosixNode::NONE)
    {
    }

    int getGroup() const { return group; }
    int getGroupsBefore() const { return groupsBefore; }
    int getGroupsOfAlternatives() const { return groupsOfAlternatives; }
    bool isInFirstAlternative() const { return inFirstAlternative; }

    /**
    @return the node of the alternatives that are complete
    */
    int getAlternatives() const { return alternatives; }
    void setAlternatives(int node) { alternatives = node; }

    /**
    @return the node of the pieces of the current alternative
    */
    int getBranch() const { return branch; }
    void setBranch(int node) { branch = node; }

    /**
    Starts another alternative.
    @param completedGroups the groups that were closed up to now
    */
    void
    startAlternative(int completedGroups)
    {
        groupsOfAlternatives = completedGroups;
        inFirstAlternative = false;
        branch = _PosixNode::NONE;
    }
};

}
}
}

#endif
