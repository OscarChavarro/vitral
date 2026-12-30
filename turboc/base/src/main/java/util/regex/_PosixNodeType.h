#ifndef __JAVA_POSIX_NODE_TYPE__
#define __JAVA_POSIX_NODE_TYPE__

/**
What a node of the tree of an expression is, or a state of its automaton.
*/
class _PosixNodeType {
  public:
    enum Value {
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
};

#endif
