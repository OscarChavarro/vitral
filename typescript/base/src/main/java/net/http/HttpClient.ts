import { CompletionStage } from "../../util/concurrent/CompletionStage.js";
export interface HttpRequest {
    readonly url: string | URL;
    readonly init?: RequestInit;
}
export class HttpClient {
    /// BORROW: `requestRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    public sendAsync(requestRef: HttpRequest): CompletionStage<Response> {
        return new CompletionStage(globalThis.fetch(requestRef.url, requestRef.init));
    }
    /// OWN (return): new object; the caller owns it
    public static newHttpClient(): HttpClient {
        return new HttpClient();
    }
    public static newBuilder(): { build(): HttpClient } {
        return { build: () => new HttpClient() };
    }
}
