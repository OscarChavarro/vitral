import { IllegalArgumentException } from "../../lang/IllegalArgumentException.js";

/** Java's `java.util.regex.PatternSyntaxException`. */
export class PatternSyntaxException extends IllegalArgumentException {
    private readonly desc: string;
    private readonly pattern: string;
    private readonly index: number;

    public constructor(desc: string, regex: string, index: number) {
        let message = desc;
        if (index >= 0) message += " near index " + index;
        message += "\n" + regex;
        if (index >= 0 && regex !== null && index < regex.length) {
            // As the JDK 17, it keeps the tabs, so that the mark is under its character
            message += "\n" + regex.substring(0, index).replace(/[^\t]/g, " ") + "^";
        }
        super(message);
        this.name = "PatternSyntaxException";
        this.desc = desc;
        this.pattern = regex;
        this.index = index;
    }
    public getIndex(): number {
        return this.index;
    }
    public getDescription(): string {
        return this.desc;
    }
    public getPattern(): string {
        return this.pattern;
    }
}
