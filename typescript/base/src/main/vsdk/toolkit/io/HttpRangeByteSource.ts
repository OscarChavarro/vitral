import { IOException } from "../../../java/io/IOException.js";
import type { RandomAccessByteSource } from "./RandomAccessByteSource.js";

/**
A `RandomAccessByteSource` over a resource of a web server, loaded in pages
with HTTP range requests (`Range: bytes=a-b`).

`prepare` asks for the size with `HEAD`. When the server does not give it,
or when it answers a range request with the whole resource, the whole
resource is kept and every later load is immediate.
*/
export class HttpRangeByteSource implements RandomAccessByteSource {
    /** The size of a page, the unit in which bytes are loaded and kept. */
    public static readonly PAGE_SIZE = 64 * 1024;

    private size = -1;
    private readonly pages = new Map<number, Uint8Array>();

    /**
    @param url the address of the resource
    @param fetcher the `fetch` to use, `globalThis.fetch` by default
    */
    public constructor(
        private readonly url: string,
        private readonly fetcher: typeof fetch = (input, init) => globalThis.fetch(input, init),
    ) {}

    public get length(): number {
        return this.size;
    }

    public async prepare(): Promise<void> {
        if (this.size >= 0) {
            return;
        }
        let response: Response | null = null;
        try {
            response = await this.fetcher(this.url, { method: "HEAD" });
        } catch {
            response = null;
        }
        const declared = response !== null && response.ok ? Number(response.headers.get("Content-Length")) : NaN;
        if (Number.isInteger(declared) && declared >= 0) {
            this.size = declared;
            return;
        }
        this.keepWhole((await this.fetchBytes(undefined)).bytes);
    }

    public isLoaded(start: number, end: number): boolean {
        if (start < 0 || this.size < 0 || end > this.size) {
            return false;
        }
        for (
            let page = Math.floor(start / HttpRangeByteSource.PAGE_SIZE);
            page * HttpRangeByteSource.PAGE_SIZE < end;
            page++
        ) {
            if (!this.pages.has(page)) {
                return false;
            }
        }
        return true;
    }

    public read(position: number, target: Uint8Array, offset: number, length: number): void {
        let done = 0;
        while (done < length) {
            const at = position + done;
            const page = this.pages.get(Math.floor(at / HttpRangeByteSource.PAGE_SIZE));
            if (page === undefined) {
                throw new IOException("The byte " + String(at) + " of " + this.url + " is not loaded");
            }
            const inPage = at % HttpRangeByteSource.PAGE_SIZE;
            const count = Math.min(length - done, page.length - inPage);
            target.set(page.subarray(inPage, inPage + count), offset + done);
            done += count;
        }
    }

    public async load(start: number, end: number): Promise<void> {
        await this.prepare();
        const last = Math.min(end, this.size);
        if (start >= last || this.isLoaded(start, last)) {
            return;
        }
        let first = Math.floor(start / HttpRangeByteSource.PAGE_SIZE);
        let after = Math.ceil(last / HttpRangeByteSource.PAGE_SIZE);
        while (this.pages.has(first)) {
            first++;
        }
        while (this.pages.has(after - 1)) {
            after--;
        }
        const from = first * HttpRangeByteSource.PAGE_SIZE;
        const to = Math.min(after * HttpRangeByteSource.PAGE_SIZE, this.size);
        const answer = await this.fetchBytes("bytes=" + String(from) + "-" + String(to - 1));
        if (answer.partial) {
            this.keepPages(answer.bytes, from);
        } else {
            this.keepWhole(answer.bytes);
        }
    }

    /** The bytes of the answer, and whether it is a part (206) rather than the whole resource. */
    private async fetchBytes(range: string | undefined): Promise<{ bytes: Uint8Array; partial: boolean }> {
        let response: Response;
        try {
            response = await this.fetcher(this.url, range === undefined ? {} : { headers: { Range: range } });
        } catch (error) {
            throw new IOException("Unable to fetch " + this.url + ": " + String(error));
        }
        if (!response.ok) {
            throw new IOException("Unable to fetch " + this.url + ": HTTP " + String(response.status));
        }
        return { bytes: new Uint8Array(await response.arrayBuffer()), partial: response.status === 206 };
    }

    private keepWhole(bytes: Uint8Array): void {
        this.size = bytes.length;
        this.keepPages(bytes, 0);
    }

    private keepPages(bytes: Uint8Array, from: number): void {
        for (let at = 0; at < bytes.length; at += HttpRangeByteSource.PAGE_SIZE) {
            this.pages.set(
                (from + at) / HttpRangeByteSource.PAGE_SIZE,
                bytes.subarray(at, at + HttpRangeByteSource.PAGE_SIZE),
            );
        }
    }
}
