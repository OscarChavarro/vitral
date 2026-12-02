#ifndef __VOID__
#define __VOID__

/**
Emulation of `java.lang.Void`: it has no instances, so a `Void*` is always
NULL, as the `Void` results of Java (`Callable<Void*>` returns NULL).
*/
class Void {
  private:
    Void();
};

#endif
