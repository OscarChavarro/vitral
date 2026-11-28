import { IOException } from "../../io/IOException.js";

/** `java.util.zip.ZipException`: a ZIP or GZIP format error. */
export class ZipException extends IOException {
    public constructor(message?: string) {
        super(message);
        this.name = "ZipException";
    }
}
