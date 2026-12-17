#!/usr/bin/env python3
"""Check panel SVGs for elements VCV Rack cannot draw.

Rack renders panels with nanosvg, which ignores <text> and <image>
elements. Any visible one is missing in Rack even if it shows in Inkscape:
convert text with Path > Object to Path, and redraw images as vectors.
Elements inside hidden layers (display:none) are ignored.

Usage: python3 res/check_panels.py [file.svg ...]
With no arguments, checks every res/TL_*.svg. Exits with 1 on problems.
"""

import glob
import os
import sys
import xml.etree.ElementTree as ET

SVG = "{http://www.w3.org/2000/svg}"
INKSCAPE_LABEL = "{http://www.inkscape.org/namespaces/inkscape}label"
UNSUPPORTED = {"text": "text (convert with Path > Object to Path)", "image": "embedded image"}


def is_hidden(element, parents):
    while element is not None:
        style = (element.get("style") or "").replace(" ", "")
        if "display:none" in style or element.get("display") == "none":
            return True
        element = parents.get(element)
    return False


def layer_name(element, parents):
    while element is not None:
        if element.get("{http://www.inkscape.org/namespaces/inkscape}groupmode") == "layer":
            return element.get(INKSCAPE_LABEL) or element.get("id")
        element = parents.get(element)
    return "-"


def check(path):
    root = ET.parse(path).getroot()
    parents = {child: parent for parent in root.iter() for child in parent}
    problems = []
    for tag, description in UNSUPPORTED.items():
        for element in root.iter(SVG + tag):
            if is_hidden(element, parents):
                continue
            content = "".join(element.itertext()).strip() if tag == "text" else ""
            problems.append("  visible %s id=%s layer=%s %s" % (
                description, element.get("id"), layer_name(element, parents),
                repr(content) if content else ""))
    return problems


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    files = sys.argv[1:] or sorted(glob.glob(os.path.join(here, "TL_*.svg")))
    failed = False
    for path in files:
        problems = check(path)
        name = os.path.relpath(path)
        if problems:
            failed = True
            print("FAIL " + name)
            print("\n".join(problems))
        else:
            print("ok   " + name)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
