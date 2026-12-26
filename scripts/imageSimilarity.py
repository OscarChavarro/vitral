#!/usr/bin/env python3
"""Compares images of the GPU with reference images, within written limits.

    imageSimilarity.py [--freeze] LIMITS < pairs
    from imageSimilarity import measure, read_limits, check, describe

The one tool that VulkanWhittedRaytracer, povCpp and rpkCpp use to accept the
images of their Vulkan raytracers. Each program renders its scenes and keeps
its own file of limits; this file has the metrics and the rule.

Each line of `pairs` is `name image reference`. LIMITS has a line for each
name, with the greatest (or, for the ones with >=, the least) value of the
metrics that matter there, and the reason when it is not the usual one:

    level3/drums over8<=0.113 rmse<=0.02  # a loose spot at the edge of a drum

Metrics:
    ae       pixels that are not equal
    maximum  greatest difference of a channel, of 255
    overN    % of the pixels with a channel that differs more than N of 255
    rmse     root of the mean squared difference of the channels, of 1
    psnr     the same in dB, infinite for equal images
    means    greatest relative difference of the mean of a channel, in %: for
             images that only agree in distribution

--freeze writes the limits from these images instead: twice over1 and over8
plus 0.002 % (some isolated pixels change with the driver). Only after looking
at the images, because it accepts whatever they have. A limit is not loosened
without its reason.

Needs NumPy and Pillow. The exit status is 0 when every image passes.
"""
import argparse
import math
import re
import sys

import numpy
from PIL import Image


def load(path):
    return numpy.asarray(Image.open(path).convert("RGB")).astype(int)


class Measures:
    """The metrics of an image, computed when they are asked"""

    def __init__(self, image, reference):
        self.image = image
        self.reference = reference
        self.same_size = image.shape == reference.shape
        if self.same_size:
            self.difference = numpy.abs(image - reference)
            self.greatest = self.difference.max(axis=2)

    def get(self, metric):
        if not self.same_size:
            return -math.inf if metric == "psnr" else math.inf
        if metric == "ae":
            return int((self.greatest > 0).sum())
        if metric == "maximum":
            return int(self.greatest.max())
        if re.fullmatch(r"over\d+", metric):
            return float(100.0 * (self.greatest > int(metric[4:])).mean())
        if metric == "rmse":
            return float(numpy.sqrt(((self.difference / 255.0) ** 2).mean()))
        if metric == "psnr":
            rmse = self.get("rmse")
            return math.inf if rmse == 0 else -20.0 * math.log10(rmse)
        if metric == "means":
            means = self.image.mean(axis=(0, 1)), self.reference.mean(axis=(0, 1))
            return max(0.0 if a == b else 100.0 * abs(a - b) / b if b > 0 else math.inf for a, b in zip(*means))
        raise ValueError("unknown metric: " + metric)


def measure(image, reference):
    """Measures of two image files"""
    return Measures(load(image), load(reference))


def parse_limits(words):
    """The limits of a line: a list of (metric, comparison, value)"""
    limits = []
    for word in words:
        match = re.fullmatch(r"(\w+)(<=|>=)([\d.]+)", word)
        if not match:
            raise ValueError("not a limit: " + word)
        limits.append((match.group(1), match.group(2), float(match.group(3))))
    return limits


def read_limits(path):
    """The limits of each name of a file, in its order"""
    limits = {}
    with open(path) as lines:
        for line in lines:
            words = line.split("#")[0].split()
            if words:
                limits[words[0]] = parse_limits(words[1:])
    return limits


def check(measures, limits):
    """Whether the image is within all the limits"""
    return all(measures.get(metric) <= value if comparison == "<=" else measures.get(metric) >= value
               for metric, comparison, value in limits)


def describe(measures, limits):
    return "  ".join("%s %.6g (limit %g)" % (metric, measures.get(metric), value) for metric, _, value in limits)


def freeze(path, results):
    """Writes the limits of the measured names, and keeps the other ones"""
    header = []
    kept = {}
    try:
        with open(path) as lines:
            for line in lines:
                name = line.split("#")[0].split()
                if name:
                    kept[name[0]] = line.rstrip("\n")
                elif not kept:
                    header.append(line.rstrip("\n"))
    except FileNotFoundError:
        pass
    for name, measures in results.items():
        over1, over8 = (min(100.0, 2 * measures.get(metric) + 0.002) for metric in ("over1", "over8"))
        kept[name] = "%s over1<=%.4f over8<=%.4f" % (name, over1, over8)
    with open(path, "w") as output:
        output.write("\n".join(header + [kept[name] for name in sorted(kept)]) + "\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--freeze", action="store_true", help="write the limits from these images")
    parser.add_argument("limits", help="file of limits")
    arguments = parser.parse_args()
    results = {}
    failures = 0
    for line in sys.stdin:
        name, image, reference = line.split()
        try:
            results[name] = measure(image, reference)
        except OSError as error:
            print("%s: %s" % (name, error))
            failures += 1
    total = len(results) + failures
    if arguments.freeze:
        freeze(arguments.limits, results)
    limits = read_limits(arguments.limits)
    for name, measures in results.items():
        if name not in limits:
            print("%s: without limits" % name)
            failures += 1
        elif not check(measures, limits[name]):
            print("%s: %s" % (name, describe(measures, limits[name])))
            failures += 1
    print("%d of %d images within their limits" % (total - failures, total))
    return 1 if failures or not total else 0


if __name__ == "__main__":
    sys.exit(main())
