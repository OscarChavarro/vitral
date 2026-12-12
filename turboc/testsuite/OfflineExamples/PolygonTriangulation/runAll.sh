#!/bin/sh
# Triangulates every example polygon with every algorithm. For each one, the image
# (.png) and the mesh (.txt) are written to output/<algorithm>, where index.html
# shows them. The polygons that the methods monotone and earclipping do not support, listed
# in monotoneExclusions.txt, are skipped for them, and so are the constraints that a method
# does not support, listed with its name in constraintExclusions.txt. Fails if any
# triangulation fails.

SCRIPT_DIR=`dirname "$0"`
SCRIPT_DIR=`cd "$SCRIPT_DIR" && pwd`
POLYGON_DIR="../../../../etc/polygons"
PROGRAM="./build/triangulatePolygon2D"

cd "$SCRIPT_DIR" || exit 1
if [ ! -d "$POLYGON_DIR" ]; then
    echo "Polygon directory not found: $SCRIPT_DIR/$POLYGON_DIR" >&2
    exit 1
fi

# It is only built once, and not for each polygon as run.sh does.
sh ../../../scripts/runTestsuiteProgram.sh "$SCRIPT_DIR" triangulatePolygon2D "$PROGRAM" --help > /dev/null || exit 1
LD_LIBRARY_PATH="$SCRIPT_DIR/../../../base/build${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export LD_LIBRARY_PATH

failures=0
for algorithm in monotone earclipping delaunay conforming gabriel refined optimized; do
    for polygon_file in "$POLYGON_DIR"/example*.polygon; do
        name=`basename "$polygon_file" .polygon`
        if { [ "$algorithm" = monotone ] || [ "$algorithm" = earclipping ]; } &&
                grep "^$name " "$POLYGON_DIR/monotoneExclusions.txt" > /dev/null; then
            continue
        fi
        if grep "^$name \([a-z]*,\)*$algorithm\(,[a-z]*\)* " "$POLYGON_DIR/constraintExclusions.txt" > /dev/null; then
            continue
        fi
        output_name=`echo "$name" | sed 's/example/output/'`
        result="output/$algorithm/$output_name"
        if log=`"$PROGRAM" --algorithm "$algorithm" "$polygon_file" \
                --output-dir "output/$algorithm" --output "$output_name.png"`; then
            echo "$log" | grep -v "^Image written to" > "$result.txt"
            summary=`tail -n 1 "$result.txt"`
            echo "$name $summary"
        else
            echo "$name $algorithm: FAILED" >&2
            failures=`expr $failures + 1`
        fi
    done
done

echo "Images and meshes written to $SCRIPT_DIR/output, $failures failures"
[ "$failures" -eq 0 ]
