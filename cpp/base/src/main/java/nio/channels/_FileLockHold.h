#ifndef __JAVA_FILE_LOCK_HOLD__
#define __JAVA_FILE_LOCK_HOLD__

namespace java {

/**
The place of a `FileChannel` in the locks of this program, while it has the
lock of its file (internal to `FileChannel` and `FileLock`, as the
`FileLockTable` of the JDK). Deleting it releases the lock and frees the place. It is an interface,
so the programs without `FileLock` do not need its code.
*/
class _FileLockHold {
  public:
    virtual ~_FileLockHold() {}
};

}

#endif
