/*
Deep module specifiers rather than the `@vitral/base` barrel: this reader is
loaded inside every worker thread of a parallel render, and the barrel would
make each of them compile the whole library. Measured on a 72-core host, 72
workers booted in 19.7 s through the barrel and in 1.3 s through these
specifiers.
*/
import { ReaderMitScene as ReaderMitSceneParser } from "@vitral/base/vsdk/toolkit/io/geometry/mit/ReaderMitScene";
import { FileMitSceneResourceProvider } from "./FileMitSceneResourceProvider.js";

/**
The local file system edition of `vsdk.toolkit.io.geometry.ReaderMitScene`.

The parser itself lives in `@vitral/base` under its Java package and reaches
the files a scene names through a `MitSceneResourceProvider`; this class gives
it the {@link FileMitSceneResourceProvider}, so a scene file name and its
relative resources are local file names, as in Java and cpp.
*/
export class ReaderMitScene extends ReaderMitSceneParser {
    public constructor() {
        super(new FileMitSceneResourceProvider());
    }
}
