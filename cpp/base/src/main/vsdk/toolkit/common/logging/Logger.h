#ifndef __LOGGER__
#define __LOGGER__


#include "java/lang/Exception.h"
#include "java/lang/String.h"
class LogFile;
class Logger {
public:
    static const int WARNING = 1;
    static const int ERROR = 2;
    static const int FATAL_ERROR = 3;
    static const int DEBUG = 4;
    static const int VERBOSE = 5;

    static bool isWithSystemExit();
    static void setWithSystemExit(bool flag);
    static void setWithFatalExceptions(bool flag);

    /**
    Where the reports go from now on: an open log, or nullptr (the default)
    for the standard error. While the log is closed they go to the standard
    error too. The log stays owned by the caller.
    */
    /// BORROW: `logRef`: log of the caller, or null; must live until it is replaced; never deleted
    /// here.
    static void setOutput(LogFile *logRef);
    /// BORROW (return): attribute `outputRef`; never deleted by the caller.
    static LogFile *getOutput();
    /**
    Makes the reports go to the standard error again if `logRef` is the
    current output. The destructor of LogFile calls it, so a deleted log is
    never used.
    */
    /// BORROW: `logRef`: only compared; never deleted here.
    static void forgetOutput(const LogFile *logRef);

    static void reportMessage(const java::String& className, int level, const java::String& method, const java::String& message);
    /// BORROW: `causeRef`: valid during the call; never deleted here.
    static void reportMessageWithException(const java::String& className, int level, const java::String& method, const java::String& message, const java::Exception* causeRef);

private:
    static bool withSystemExit;
    static bool withFatalExceptions;
    /// BORROW: log of the program, or null; the destructor of the log sets it to null. Thread
    /// safety: not protected; set it before starting threads that report, and delete the log after
    /// they end.
    static LogFile *outputRef;
    /// C++ port note: emulates the lazy Java static initializer.
    static bool staticInitialized;
    static void staticInitialize();
    static void println(const java::String& line);
    /// BORROW: `causeRef`: valid during the call; never deleted here.
    static void processFatalError(const java::String& method, const java::String& message, const java::Exception* causeRef);
};


#endif
