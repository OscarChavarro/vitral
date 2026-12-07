/** The media type of an image, from its first bytes. */
export class ImageMediaType {
    /** @return the media type, or "" when the bytes are not a known image format */
    public static of(bytes: Uint8Array): string {
        const starts = (...signature: number[]): boolean => signature.every((b, i) => bytes[i] === b);
        if (starts(0xff, 0xd8, 0xff)) {
            return "image/jpeg";
        }
        if (starts(0x89, 0x50, 0x4e, 0x47)) {
            return "image/png";
        }
        if (starts(0x47, 0x49, 0x46, 0x38)) {
            return "image/gif";
        }
        if (starts(0x42, 0x4d)) {
            return "image/bmp";
        }
        if (starts(0x44, 0x44, 0x53, 0x20)) {
            return "image/vnd-ms.dds";
        }
        return "";
    }
}
