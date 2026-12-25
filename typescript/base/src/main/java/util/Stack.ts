import { ArrayList } from "./ArrayList.js";
import { EmptyStackException } from "./EmptyStackException.js";

/** Emulation of `java.util.Stack`: a list whose last element is the top. */
export class Stack<T> extends ArrayList<T> {
    public push(item: T): T {
        this.add(item);
        return item;
    }
    /** @throws EmptyStackException when the stack is empty */
    public pop(): T {
        if (this.empty()) throw new EmptyStackException();
        return this.removeAt(this.size() - 1);
    }
    /** @throws EmptyStackException when the stack is empty */
    public peek(): T {
        if (this.empty()) throw new EmptyStackException();
        return this.get(this.size() - 1);
    }
    public empty(): boolean {
        return this.isEmpty();
    }
    public search(item: T): number {
        const index = this.lastIndexOf(item);
        return index < 0 ? -1 : this.size() - index;
    }
}
