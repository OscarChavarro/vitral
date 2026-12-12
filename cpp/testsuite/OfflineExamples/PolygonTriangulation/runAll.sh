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
program="./build/triangulatePolygon2D"

cd "$script_dir"
if [ ! -d "$polygon_dir" ]; then
    echo "Polygon directory not found: $script_dir/$polygon_dir" >&2
    exit 1
fi

# It is only built once, and not for each polygon as run.sh does.
../../../scripts/runTestsuiteProgram.sh "$script_dir" triangulatePolygon2D "$program" --help > /dev/null

failures=0
for algorithm in "${algorithms[@]}"; do
    for polygon_file in "$polygon_dir"/example*.polygon; do
        name="$(basename "$polygon_file" .polygon)"
        if { [ "$algorithm" = monotone ] || [ "$algorithm" = earclipping ]; } &&
                grep -q "^$name " "$polygon_dir/monotoneExclusions.txt"; then
            continue
        fi
        if grep -Eq "^$name ([a-z]+,)*$algorithm(,[a-z]+)* " "$polygon_dir/constraintExclusions.txt"; then
            continue
        fi
        result="output/$algorithm/${name/example/output}"
        if log="$("$program" --algorithm "$algorithm" "$polygon_file" \
                --output-dir "output/$algorithm" --output "$(basename "$result").png")"; then
            grep -v "^Image written to" <<< "$log" > "$result.txt"
            echo "$name $(tail -n 1 "$result.txt")"
        else
            echo "$name $algorithm: FAILED" >&2
            failures=$((failures + 1))
        fi
    done
done

echo "Images and meshes written to $script_dir/output, $failures failures"
[ "$failures" -eq 0 ]
