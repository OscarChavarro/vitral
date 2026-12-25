/**
`String.hashCode()` of a JavaScript string, over its UTF-16 units. It lives
apart from `String` so that the collections do not load the formatter.
*/
export function stringHashCode(text: string): number {
    let hash = 0;
    for (let i = 0; i < text.length; i++) {
        hash = (Math.imul(31, hash) + text.charCodeAt(i)) | 0;
    }
    return hash;
}
