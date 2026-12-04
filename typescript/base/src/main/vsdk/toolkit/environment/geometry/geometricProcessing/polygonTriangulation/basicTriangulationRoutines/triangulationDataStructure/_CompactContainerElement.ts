/** Element of a `_CompactContainer`. */
export interface _CompactContainerElement {
    /**
    The time stamp belongs to the place: the container gives it when the place
    is used for the first time, and it is the same for all the elements that
    occupy the place. So the time stamps are consecutive numbers from zero.
    */
    getTimeStamp(): number;
    setTimeStamp(stamp: number): void;

    /** Gives the element its initial state, also when its place is used again. */
    construct(): void;
}
