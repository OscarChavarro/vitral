import type { OutputStream } from "../../../../../../java/io/OutputStream.js";
import type { List } from "../../../../../../java/util/List.js";
import { String as JavaString } from "../../../../../../java/lang/String.js";

/**
Accumulator for ISO 10303-21 entity instances. Owns the monotonically
growing entity-id counter and the buffered DATA section text. Also
provides the shared formatting utilities used by all other emitters in
this module.

Although `public`, this class is an internal collaborator of `StepWriter`
(hence the leading underscore in the file name). External callers should
use `StepWriter`.
*/
export class _StepEntityBuffer {
    private dataSection: string;
    private nextEntityId: number;

    public constructor() {
        this.dataSection = "";
        this.nextEntityId = 1;
    }

    public nextId(): number {
        const id = this.nextEntityId;
        this.nextEntityId = (this.nextEntityId + 1) | 0;
        return id;
    }

    public appendEntity(id: number, body: string): void {
        this.dataSection += "#" + id + "=" + body + ";" + "\n";
    }

    public writeTo(stream: OutputStream): void {
        // String.getBytes() with the default (UTF-8) charset
        const data = new TextEncoder().encode(this.dataSection);
        stream.writeBytes(data, 0, data.length);
    }

    //=================================================================

    public static refList(ids: List<number> | readonly number[]): string {
        let sb = "";
        const size = Array.isArray(ids) ? ids.length : (ids as List<number>).size();
        let i: number;
        for (i = 0; i < size; i++) {
            if (i > 0) {
                sb += ",";
            }
            sb += "#" + (Array.isArray(ids) ? ids[i]! : (ids as List<number>).get(i));
        }
        return sb;
    }

    public static fmt(value: number): string {
        if (value === 0.0) {
            return "0.0";
        }
        return JavaString.format("%.15E", value).toString();
    }

    public static escape(text: string | null): string {
        if (text === null) {
            return "";
        }
        return text.replaceAll("\\", "\\\\").replaceAll("'", "''");
    }
}
