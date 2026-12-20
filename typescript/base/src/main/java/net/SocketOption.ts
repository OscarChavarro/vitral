/**
Emulation of `java.net.SocketOption`: an option of a socket, whose value is of
type T. As in Java, the standard ones are the constants of
`StandardSocketOptions`, and an option is only equal to itself.
*/
export class SocketOption<T> {
    /** Type of the value; it only exists for the compiler. */
    declare private readonly valueType: T;

    public constructor(private readonly text: string) {}

    public name(): string {
        return this.text;
    }
}
