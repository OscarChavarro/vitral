import { Exception } from "../../lang/Exception.js";

/**
`java.util.zip.DataFormatException`: compressed data that are damaged, or that
are not in the format of the reader.
*/
export class DataFormatException extends Exception {
    public constructor(message?: string) {
        super(message);
        this.name = "DataFormatException";
    }
}
