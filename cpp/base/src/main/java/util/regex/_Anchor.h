#ifndef __JAVA_ANCHOR__
#define __JAVA_ANCHOR__

namespace java {
namespace util {
namespace regex {

/**
A condition on the place of the text, that takes no characters.
*/
enum class _Anchor {
    /// `^`
    LineFirst,
    /// `$`
    LineLast,
    /// The start of the text, after a backslash and a grave accent
    BufferFirst,
    /// The end of the text, after a backslash and an apostrophe
    BufferLast,
    /// `\\<`
    WordFirst,
    /// `\\>`
    WordLast,
    /// Half of `\\B`
    InsideWord,
    /// The other half of `\\B`
    InsideNotWord
};

}
}
}

#endif
