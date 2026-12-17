#!/usr/bin/env python3
"""Export the editable panel masters to the release panels VCV Rack loads.

The masters in panels/ keep everything needed to edit them in Inkscape:
hidden reference images, hidden editable text, the hidden components layer
read by svg_positions_to_vcv.py, and Inkscape metadata. Rack draws panels
with nanosvg, which skips all of that, so the release copy in res/ drops:

- every element hidden with display:none (and everything inside it),
- <image> and <text> elements (nanosvg never draws them),
- Inkscape/Sodipodi metadata elements and attributes.

Everything nanosvg draws is kept exactly, and this script checks it: the
list of drawable elements, with their attributes and the styles and
transforms they inherit, must be the same in the master and in the export.
It also refuses a master with visible <text> or <image> (see
check_panels.py).

Usage: python3 panels/export_panels.py [panels/TL_X.svg ...]
With no arguments, exports every panels/TL_*.svg to res/.
"""

import glob
import os
import sys
import xml.etree.ElementTree as ET

SVG_NS = "http://www.w3.org/2000/svg"
XLINK_NS = "http://www.w3.org/1999/xlink"
INKSCAPE_NS = "http://www.inkscape.org/namespaces/inkscape"
SODIPODI_NS = "http://sodipodi.sourceforge.net/DTD/sodipodi-0.dtd"
EDITOR_NAMESPACES = (INKSCAPE_NS, SODIPODI_NS)
SVG = "{%s}" % SVG_NS

DRAWABLE = {"path", "rect", "circle", "ellipse", "line", "polyline", "polygon"}
NEVER_DRAWN = {"image", "text", "metadata", "title", "desc"}
INHERITED = ("style", "transform", "fill", "stroke", "stroke-width", "opacity",
             "fill-opacity", "stroke-opacity", "fill-rule", "display")

ET.register_namespace("", SVG_NS)
ET.register_namespace("xlink", XLINK_NS)


def local(tag):
    return tag.split("}", 1)[-1] if isinstance(tag, str) else ""


def namespace(name):
    return name[1:].split("}", 1)[0] if name.startswith("{") else ""


def hidden(element):
    style = (element.get("style") or "").replace(" ", "")
    return "display:none" in style or element.get("display") == "none"


def strip(element):
    """Remove hidden, never-drawn and editor-only children, recursively."""
    for child in list(element):
        if (namespace(child.tag) in EDITOR_NAMESPACES or local(child.tag) in NEVER_DRAWN
                or hidden(child)):
            element.remove(child)
        else:
            strip(child)
    for name in list(element.attrib):
        if namespace(name) in EDITOR_NAMESPACES:
            del element.attrib[name]


def drawables(root):
    """Visible drawable elements in document order, each with what it inherits."""
    result = []

    def walk(element, inherited):
        if hidden(element) or local(element.tag) in NEVER_DRAWN:
            return
        if namespace(element.tag) in EDITOR_NAMESPACES or local(element.tag) == "defs":
            return
        own = tuple((k, element.get(k)) for k in INHERITED if element.get(k) is not None)
        if local(element.tag) in DRAWABLE:
            attrs = tuple(sorted((k, v) for k, v in element.attrib.items()
                                 if namespace(k) not in EDITOR_NAMESPACES))
            result.append((local(element.tag), attrs, inherited))
        for child in element:
            walk(child, inherited + (own,))

    walk(root, ())
    return result


def defs_signature(root):
    """Gradients and other definitions, which drawn elements may reference."""
    out = []

    def walk(element):
        if namespace(element.tag) in EDITOR_NAMESPACES:
            return  # e.g. inkscape:path-effect: the path data already holds the result
        attrs = tuple(sorted((k, v) for k, v in element.attrib.items()
                             if namespace(k) not in EDITOR_NAMESPACES))
        out.append((local(element.tag), attrs))
        for child in element:
            walk(child)

    for d in root.iter(SVG + "defs"):
        walk(d)
    return out


def visible_unsupported(root):
    problems = []

    def walk(element, shown):
        shown = shown and not hidden(element)
        if shown and local(element.tag) in ("text", "image"):
            problems.append("%s id=%s" % (local(element.tag), element.get("id")))
        for child in element:
            walk(child, shown)

    walk(root, True)
    return problems


def export(master, out_path):
    tree = ET.parse(master)
    root = tree.getroot()
    problems = visible_unsupported(root)
    if problems:
        raise SystemExit("%s: visible element Rack cannot draw: %s" % (master, ", ".join(problems)))

    before = drawables(root)
    before_defs = defs_signature(root)
    root_attrs = {k: root.get(k) for k in ("width", "height", "viewBox")}

    strip(root)

    after = drawables(root)
    if after != before or defs_signature(root) != before_defs or \
            {k: root.get(k) for k in root_attrs} != root_attrs:
        raise SystemExit("%s: export would change what Rack draws; nothing written" % master)

    tree.write(out_path, encoding="utf-8", xml_declaration=True)
    return len(before)


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    res = os.path.join(os.path.dirname(here), "res")
    masters = sys.argv[1:] or sorted(glob.glob(os.path.join(here, "TL_*.svg")))
    total_in = total_out = 0
    for master in masters:
        out_path = os.path.join(res, os.path.basename(master))
        shapes = export(master, out_path)
        size_in, size_out = os.path.getsize(master), os.path.getsize(out_path)
        total_in += size_in
        total_out += size_out
        print("%-16s %6d KB -> %5d KB  (%d drawn elements, unchanged)" % (
            os.path.basename(master), size_in // 1024, size_out // 1024, shapes))
    print("total            %6d KB -> %5d KB" % (total_in // 1024, total_out // 1024))


if __name__ == "__main__":
    main()
