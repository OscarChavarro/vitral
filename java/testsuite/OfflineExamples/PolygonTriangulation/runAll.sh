#!/usr/bin/env bash
# Triangulates every example polygon with every algorithm. For each one, the image
# (.png) and the mesh (.txt) are written to output/<algorithm>, where index.html
# shows them. The polygons that the methods monotone and earclipping do not support, listed
# in monotoneExclusions.txt, are skipped for them, and so are the constraints that a method
# does not support, listed with its name in constraintExclusions.txt. Fails if any
# triangulation fails.
set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
polygon_dir="../../../../etc/polygons"
algorithms=(monotone earclipping delaunay conforming gabriel refined optimized)

cd "$script_dir"
if [ ! -d "$polygon_dir" ]; then
    echo "Polygon directory not found: $script_dir/$polygon_dir" >&2
    exit 1
fi

# It is only built once, and not for each polygon as run.sh does.
class_path="$(gradle --quiet :testsuite:OfflineExamples:PolygonTriangulation:printRuntimeClasspath)"
program=(java -XX:+UseSerialGC -Djava.awt.headless=true -cp "$class_path" PolygonTriangulation)

log_dir="$(mktemp -d)"
trap 'rm -rf "$log_dir"' EXIT

# Writes to the standard output the name of each polygon that an algorithm supports.
polygons_of() {
    local algorithm="$1" polygon_file name
    for polygon_file in "$polygon_dir"/example*.polygon; do
        name="$(basename "$polygon_file" .polygon)"
        if { [ "$algorithm" = monotone ] || [ "$algorithm" = earclipping ]; } &&
                grep -q "^$name " "$polygon_dir/monotoneExclusions.txt"; then
            continue
        fi
        if grep -Eq "^$name ([a-z]+,)*$algorithm(,[a-z]+)* " "$polygon_dir/constraintExclusions.txt"; then
            continue
        fi
        echo "$name"
    done
}

# The log is only left there if the program does not fail.
triangulate() {
    local algorithm="$1" name="$2"
    local log="$log_dir/$algorithm-$name"
    if "${program[@]}" --algorithm "$algorithm" "$polygon_dir/$name.polygon" \
            --output-dir "output/$algorithm" --output "${name/example/output}.png" > "$log.part"; then
        mv "$log.part" "$log"
    fi
}

# One process for each processor, as the Java virtual machine is slow to start.
for algorithm in "${algorithms[@]}"; do
    for name in $(polygons_of "$algorithm"); do
        while [ "$(jobs -rp | wc -l)" -ge "$(nproc)" ]; do
            wait -n || true
        done
        triangulate "$algorithm" "$name" &
    done
done
wait

failures=0
for algorithm in "${algorithms[@]}"; do
    for name in $(polygons_of "$algorithm"); do
        result="output/$algorithm/${name/example/output}"
        if [ -f "$log_dir/$algorithm-$name" ]; then
            grep -v "^Image written to" "$log_dir/$algorithm-$name" > "$result.txt"
            echo "$name $(tail -n 1 "$result.txt")"
        else
            echo "$name $algorithm: FAILED" >&2
            failures=$((failures + 1))
        fi
    done
done

echo "Images and meshes written to $script_dir/output, $failures failures"
[ "$failures" -eq 0 ]
