import type { OutputStream } from "../../../../../../java/io/OutputStream.js";
import { FilePersistenceElement } from "../../../FilePersistenceElement.js";
import { _StepEntityBuffer } from "./_StepEntityBuffer.js";

const escape = _StepEntityBuffer.escape;

/**
Writes the fixed ISO 10303-21 wrapper of a STEP file: the leading
ISO-10303-21 / HEADER section with FILE_DESCRIPTION, FILE_NAME and
FILE_SCHEMA, the DATA / ENDSEC delimiters, and the closing
END-ISO-10303-21 sentinel.

This is an internal collaborator of `StepWriter`.
*/
export class _StepHeaderWriter extends FilePersistenceElement {
    public static readonly SCHEMA_AP242 = "AP242_MANAGED_MODEL_BASED_3D_ENGINEERING_MIM_LF{1 0 10303 442 3 1 4}";

    private constructor() {
        super();
    }

    public static writeHeader(stream: OutputStream, productName: string): void {
        // SimpleDateFormat("yyyy-MM-dd'T'HH:mm:ss") in UTC
        const timestamp = new globalThis.Date().toISOString().substring(0, 19);

        FilePersistenceElement.writeAsciiLine(stream, "ISO-10303-21;");
        FilePersistenceElement.writeAsciiLine(stream, "HEADER;");
        FilePersistenceElement.writeAsciiLine(
            stream,
            "FILE_DESCRIPTION(('Polyhedral B-Rep exported from VITRAL kernel'),'2;1');",
        );
        FilePersistenceElement.writeAsciiLine(
            stream,
            "FILE_NAME('" +
                escape(productName) +
                "','" +
                timestamp +
                "',('VITRAL'),('VITRAL'),'VITRAL stepCad writer','VITRAL','');",
        );
        FilePersistenceElement.writeAsciiLine(stream, "FILE_SCHEMA(('" + _StepHeaderWriter.SCHEMA_AP242 + "'));");
        FilePersistenceElement.writeAsciiLine(stream, "ENDSEC;");
    }

    public static writeDataSectionOpen(stream: OutputStream): void {
        FilePersistenceElement.writeAsciiLine(stream, "DATA;");
    }

    public static writeDataSectionClose(stream: OutputStream): void {
        FilePersistenceElement.writeAsciiLine(stream, "ENDSEC;");
        FilePersistenceElement.writeAsciiLine(stream, "END-ISO-10303-21;");
    }
}
