# Sourced by the run.sh of the Vulkan programs. On macOS, Homebrew's mesa adds
# Vulkan drivers (lavapipe on the CPU, KosmicKrisp) next to MoltenVK. Restricts
# the loader to MoltenVK, the tested driver, unless the caller already chose
# drivers. Elsewhere it does nothing.
if [[ "$(uname -s)" == "Darwin" &&
      -z "${VK_DRIVER_FILES:-}" && -z "${VK_ICD_FILENAMES:-}" ]]; then
    for icd in \
        "$(brew --prefix 2>/dev/null || echo /opt/homebrew)/etc/vulkan/icd.d/MoltenVK_icd.json" \
        /opt/homebrew/etc/vulkan/icd.d/MoltenVK_icd.json \
        /usr/local/etc/vulkan/icd.d/MoltenVK_icd.json \
        /usr/local/share/vulkan/icd.d/MoltenVK_icd.json; do
        if [[ -f "${icd}" ]]; then
            export VK_DRIVER_FILES="${icd}"
            break
        fi
    done
fi
