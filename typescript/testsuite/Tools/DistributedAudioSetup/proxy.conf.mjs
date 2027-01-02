/* global process */
/** The environments of this computer are not for the others, even when the page is given to the whole network */
function isOfThisComputer(request) {
    const address = request.socket.remoteAddress ?? "";
    return address === "::1" || /^(::ffff:)?127\./.test(address);
}

// The page asks its own server for the sounds, which are in the one that `scripts/start.mjs` starts, and for the
// interiors, which are in their backend
export default {
    "/sounds": {
        target: "http://127.0.0.1:" + (process.env.SOUND_FOLDER_PORT ?? "4201"),
        changeOrigin: true,
        secure: false,
    },
    "/interiors": {
        target: "http://127.0.0.1:" + (process.env.INTERIORS_PORT ?? "4203"),
        // The backend refuses the names that are not of this computer, so it has to see the one that was called
        changeOrigin: false,
        secure: false,
        rewrite: (path) => path.replace(/^\/interiors/, ""),
        bypass: (request) => (isOfThisComputer(request) ? undefined : false),
    },
};
