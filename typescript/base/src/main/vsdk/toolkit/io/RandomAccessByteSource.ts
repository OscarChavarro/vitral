/**
The bytes of a resource that is read at random positions and may be loaded
in parts, such as a file on a web server. `WebPersistenceElement` reads one.

Loading is asynchronous; reading is synchronous and only reads bytes already
loaded, so readers of file formats stay synchronous.
*/
export interface RandomAccessByteSource {
    /** The size of the resource in bytes, or -1 until `prepare` resolves. */
    readonly length: number;
    /** Learns the size of the resource. */
    prepare(): Promise<void>;
    /** True when the bytes from `start` (included) to `end` (excluded) are loaded. */
    isLoaded(start: number, end: number): boolean;
    /** Copies loaded bytes into the target. */
    read(position: number, target: Uint8Array, offset: number, length: number): void;
    /** Loads the bytes from `start` (included) to `end` (excluded). */
    load(start: number, end: number): Promise<void>;
}
