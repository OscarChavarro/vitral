#ifndef __JAVA_RUNTIME__
#define __JAVA_RUNTIME__

namespace java {

/**
Emulation of `java.lang.Runtime`: the part about the processors.
*/
class Runtime {
  private:
    Runtime() = default;

  public:
    Runtime(const Runtime &) = delete;
    Runtime &operator=(const Runtime &) = delete;

    static Runtime &getRuntime();

    /** @return the processors that the program can use, never less than one */
    int availableProcessors() const;
};

}

#endif
