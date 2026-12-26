/**
Emulation of `java.util.concurrent.Callable`: a task that gives a result and may
throw. Where Java takes a lambda, the classes of this package also take a
function.
*/
export interface Callable<T> {
    call(): T;
}
