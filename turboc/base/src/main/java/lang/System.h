#ifndef __SYSTEM__
#define __SYSTEM__

#include "java/io/FileInputStream.h"
#include "java/io/FileOutputStream.h"
#include "java/io/PrintStream.h"
#include "java/lang/String.h"

class System {
  public:
    // Public as in Java, whose programs write to these streams
    static PrintStream out;
    static PrintStream err;
    /// The standard input. `read(buffer, ...)` waits until the buffer is full
    /// or the input ends; `read()` gives each byte as soon as it arrives
    static FileInputStream in;
    static void exit(int status);
    static long long nanoTime();
    static long long currentTimeMillis();

    /**
    @param key name of a system property
    @return its value, or an empty string if it is not set (Java returns
    null)
    */
    static String getProperty(const String& key);

    /**
    @param key name of a system property
    @param defaultValue value returned if the property is not set
    @return the value of the property, or the default value
    */
    static String getProperty(const String& key,
                                    const String& defaultValue);

    /**
    @param name name of a variable of the environment
    @return its value, or an empty string if it is not set (Java returns
    null)
    */
    static String getenv(const String& name);

    /**
    Sets a system property (as `-Dkey=value` does in Java).
    @param key name of the property
    @param value value of the property
    @return its previous value, or an empty string if it was not set (Java
    returns null)
    */
    static String setProperty(const String& key, const String& value);
};


#endif
