import type { OutputStream } from "../../../../../../java/io/OutputStream.js";
import { PersistenceElement } from "../../../PersistenceElement.js";
import { _StepEntityBuffer } from "./_StepEntityBuffer.js";

const escape = _StepEntityBuffer.escape;

/**
Writes the fixed ISO 10303-21 wrapper of a STEP file: the leading
ISO-10303-21 / HEADER section with FILE_DESCRIPTION, FILE_NAME and
FILE_SCHEMA, the DATA / ENDSEC delimiters, and the closing
END-ISO-10303-21 sentinel.

This is an internal collaborator of `StepWriter`.
*/
export class _StepHeaderWriter extends PersistenceElement {
    public static readonly SCHEMA_AP242 = "AP242_MANAGED_MODEL_BASED_3D_ENGINEERING_MIM_LF{1 0 10303 442 3 1 4}";

    private constructor() {
        super();
    }

    public static writeHeader(stream: OutputStream, productName: string): void {
        // SimpleDateFormat("yyyy-MM-dd'T'HH:mm:ss") in UTC
        const timestamp = new globalThis.Date().toISOString().substring(0, 19);

        PersistenceElement.writeAsciiLine(stream, "ISO-10303-21;");
        PersistenceElement.writeAsciiLine(stream, "HEADER;");
        PersistenceElement.writeAsciiLine(
            stream,
            "FILE_DESCRIPTION(('Polyhedral B-Rep exported from VITRAL kernel'),'2;1');",
        );
        PersistenceElement.writeAsciiLine(
            stream,
            "FILE_NAME('" +
                escape(productName) +
                "','" +
                timestamp +
                "',('VITRAL'),('VITRAL'),'VITRAL stepCad writer','VITRAL','');",
        );
        PersistenceElement.writeAsciiLine(stream, "FILE_SCHEMA(('" + _StepHeaderWriter.SCHEMA_AP242 + "'));");
        PersistenceElement.writeAsciiLine(stream, "ENDSEC;");
    }

    public static writeDataSectionOpen(stream: OutputStream): void {
        PersistenceElement.writeAsciiLine(stream, "DATA;");
    }

    public static writeDataSectionClose(stream: OutputStream): void {
        PersistenceElement.writeAsciiLine(stream, "ENDSEC;");
        PersistenceElement.writeAsciiLine(stream, "END-ISO-10303-21;");
    }
}
