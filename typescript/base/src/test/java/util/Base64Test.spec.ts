import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "../../../main/java/lang/IllegalArgumentException.js";
import { Base64 } from "../../../main/java/util/Base64.js";

/* Ports of the C++ tests of `Base64`. */

function encode(text: string): string {
    return Base64.getEncoder().encodeToString(new TextEncoder().encode(text));
}

describe("Base64Test", () => {
    // The examples of RFC 4648
    it("given_theTextsOfTheRfc_when_encoded_then_theyHaveTheirPadding", () => {
        expect(["", "f", "fo", "foo", "foobar"].map(encode)).toEqual(["", "Zg==", "Zm8=", "Zm9v", "Zm9vYmFy"]);
    });

    it("given_allTheBytes_when_encodedAndDecoded_then_theyAreTheSame", () => {
        // 1. Arrange
        const bytes: Uint8Array = Uint8Array.from({ length: 256 }, (_, i) => i);

        // Action
        const decoded: Uint8Array = Base64.getDecoder().decode(Base64.getEncoder().encodeToString(bytes));

        // Assert
        expect(decoded).toEqual(bytes);
        expect(Base64.getDecoder().decode(Base64.getEncoder().encode(bytes.subarray(1)))).toEqual(bytes.subarray(1));
        expect(Base64.getDecoder().decode("Zm8")).toEqual(new TextEncoder().encode("fo"));
    });

    // With the messages of the JDK 17
    it.each([
        ["Zg=", "Input byte array has wrong 4-byte ending unit"],
        ["Z", "Input byte[] should at least have 2 bytes for base64 bytes"],
        ["Zm9*", "Illegal base64 character 2a"],
        ["Zg==Zg==", "Input byte array has incorrect ending byte at 4"],
        ["Zm9vZ", "Last unit does not have enough valid bits"],
    ])("given_wrongTexts_when_decoded_then_anExceptionIsThrown %s", (text, message) => {
        const decode = (): Uint8Array => Base64.getDecoder().decode(text);
        expect(decode).toThrow(IllegalArgumentException);
        expect(decode).toThrow(message);
    });
});
