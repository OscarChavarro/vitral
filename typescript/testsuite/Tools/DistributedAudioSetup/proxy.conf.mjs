/* global process */
// The page asks its own server for the sounds, which are in the one that `scripts/start.mjs` starts
export default {
    "/sounds": {
        target: "http://127.0.0.1:" + (process.env.SOUND_FOLDER_PORT ?? "4201"),
        changeOrigin: true,
        secure: false,
    },
};
