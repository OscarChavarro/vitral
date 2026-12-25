#ifndef __READER_OBJ_LINES__
#define __READER_OBJ_LINES__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"

// The tokens of the lines of OBJ and MTL files.
//
// Where Java throws an IOException for a malformed line, these methods
// answer FALSE, with the message of the exception as the problem.
class _ReaderObjLines {
  public:
    static ArrayList<String> tokens(const String& line);

    // The token at the place of the line; FALSE when the line has no token
    // there.
    /// BORROW: `valueRef`, `problemRef`: valid during the call; never deleted here.
    static BOOLEAN token(const ArrayList<String>& tokens, int at, const String& line,
                         String* valueRef, String* problemRef);

    // FALSE, with the problem of the malformed line.
    /// BORROW: `problemRef`: valid during the call; never deleted here.
    static BOOLEAN malformed(const String& line, String* problemRef);

    // `Double.parseDouble` and `Integer.parseInt` without exceptions: FALSE
    // when the text is not a number.
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    static BOOLEAN parseDouble(const String& text, double* valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    static BOOLEAN parseInt(const String& text, int* valueRef);
};

#endif
