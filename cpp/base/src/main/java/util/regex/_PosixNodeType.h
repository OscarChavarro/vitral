#ifndef __JAVA_POSIX_NODE_TYPE__
#define __JAVA_POSIX_NODE_TYPE__

namespace java {
namespace util {
namespace regex {

/**
What a node of the tree of an expression is, or a state of its automaton.
*/
enum class _PosixNodeType {
    /// A character of a set
    Character,
    Anchor,
    /// The text of a group
    BackReference,
    Concatenation,
    /// Without the right node, the left one is optional
    Alternative,
    /// Repetition from zero times
    Asterisk,
    Group,
    OpenGroup,
    CloseGroup,
    End
};

}
}
}

#endif
