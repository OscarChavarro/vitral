#ifndef __RUNTIME__
#define __RUNTIME__

/**
Emulation of `java.lang.Runtime`: the part about the processors.
*/
class Runtime {
  private:
    Runtime() {}
    Runtime(const Runtime &other);
    Runtime &operator=(const Runtime &other);

  public:
    static Runtime &getRuntime();

    /**
    @return the processors that the program can use, never less than one;
    one without POSIX threads, as no thread is ever started
    */
    int availableProcessors() const;
};

#endif
