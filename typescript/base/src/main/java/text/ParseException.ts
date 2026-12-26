import { Exception } from "../lang/Exception.js";

/** `java.text.ParseException`: a text does not have the expected format. */
export class ParseException extends Exception {
    public constructor(
        message: string,
        private readonly errorOffset: number,
    ) {
        super(message);
        this.name = "ParseException";
    }

    /** @returns the place of the text where the error is */
    public getErrorOffset(): number {
        return this.errorOffset;
    }
}
