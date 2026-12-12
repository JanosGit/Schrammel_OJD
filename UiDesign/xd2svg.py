#!/usr/bin/env python3
"""
Converts an artboard of an Adobe XD (.xd) file into a standalone SVG, without needing Adobe XD.

An .xd file is a zip archive. Each artboard's scene graph is stored as JSON in
artwork/artboard-<id>/graphics/graphicContent.agc. This script reads that JSON and writes the equivalent
SVG, keeping every XD layer as an SVG element whose id is derived from the layer name. A web UI can then
address the layers directly, e.g. document.getElementById ("Bypass_On").

Effects are translated the same way XD's own SVG export does it (see the existing exports in
BinaryResources/Graphics): a drop shadow with blur radius r becomes an feGaussianBlur with stdDeviation r,
and the filter region is the element's bounds, moved by the shadow offset and grown by 3 * r.

Supported: groups, rect, circle, ellipse, line, path and compound (boolean) shapes, solid fills and strokes,
linear and radial gradients, inside/centre/outside stroke alignment, opacity, drop shadows, object blur,
clip masks and hidden layers. Text, images, symbols and background blur are not used by the OJD design and
are reported as warnings.

Only the Python 3 standard library is needed. Run with --help for usage.
"""

import argparse
import fnmatch
import json
import math
import re
import sys
import zipfile
from xml.sax.saxutils import quoteattr

#=======================================================================================================================
# Number formatting

PRECISION = 3


def fmt (value):
    """Formats a number compactly, rounded to PRECISION decimals."""
    text = f"{round (float (value), PRECISION):.{PRECISION}f}".rstrip ("0").rstrip (".")
    return "0" if text in ("-0", "") else text


NUMBER_PATTERN = re.compile (r"-?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?")


def round_numbers_in (text):
    return NUMBER_PATTERN.sub (lambda m: fmt (m.group()), text)


def warn (message):
    print (f"warning: {message}", file=sys.stderr)

#=======================================================================================================================
# Geometry helpers


class Matrix:
    """A 2D affine transform, laid out like SVG's matrix(a b c d e f)."""

    def __init__ (self, a=1.0, b=0.0, c=0.0, d=1.0, e=0.0, f=0.0):
        self.a, self.b, self.c, self.d, self.e, self.f = a, b, c, d, e, f

    @staticmethod
    def from_xd (t):
        if not t:
            return Matrix()
        return Matrix (t.get ("a", 1), t.get ("b", 0), t.get ("c", 0), t.get ("d", 1), t.get ("tx", 0), t.get ("ty", 0))

    @staticmethod
    def translation (x, y):
        return Matrix (e=x, f=y)

    def __mul__ (self, other):
        """self * other: applies other first, then self."""
        return Matrix (self.a * other.a + self.c * other.b,
                       self.b * other.a + self.d * other.b,
                       self.a * other.c + self.c * other.d,
                       self.b * other.c + self.d * other.d,
                       self.a * other.e + self.c * other.f + self.e,
                       self.b * other.e + self.d * other.f + self.f)

    def apply (self, x, y):
        return self.a * x + self.c * y + self.e, self.b * x + self.d * y + self.f

    def _is_close (self, value, target):
        return abs (value - target) < 10 ** -(PRECISION + 1)

    def is_translation (self):
        return (self._is_close (self.a, 1) and self._is_close (self.b, 0)
                and self._is_close (self.c, 0) and self._is_close (self.d, 1))

    def to_svg (self):
        """Returns the SVG transform attribute value, or None for the identity."""
        if self.is_translation():
            if self._is_close (self.e, 0) and self._is_close (self.f, 0):
                return None
            return f"translate({fmt (self.e)} {fmt (self.f)})"
        return "matrix({})".format (" ".join (fmt (v) for v in (self.a, self.b, self.c, self.d, self.e, self.f)))


class Rect:
    """An axis aligned bounding box."""

    def __init__ (self, x0, y0, x1, y1):
        self.x0, self.y0, self.x1, self.y1 = x0, y0, x1, y1

    @staticmethod
    def from_points (points):
        xs = [p[0] for p in points]
        ys = [p[1] for p in points]
        return Rect (min (xs), min (ys), max (xs), max (ys)) if points else None

    @property
    def width (self):
        return self.x1 - self.x0

    @property
    def height (self):
        return self.y1 - self.y0

    def union (self, other):
        if other is None:
            return self
        return Rect (min (self.x0, other.x0), min (self.y0, other.y0), max (self.x1, other.x1), max (self.y1, other.y1))

    def intersection (self, other):
        if other is None:
            return self
        r = Rect (max (self.x0, other.x0), max (self.y0, other.y0), min (self.x1, other.x1), min (self.y1, other.y1))
        return r if r.width > 0 and r.height > 0 else None

    def expanded (self, amount):
        return Rect (self.x0 - amount, self.y0 - amount, self.x1 + amount, self.y1 + amount)

    def translated (self, dx, dy):
        return Rect (self.x0 + dx, self.y0 + dy, self.x1 + dx, self.y1 + dy)

    def transformed (self, matrix):
        corners = [(self.x0, self.y0), (self.x1, self.y0), (self.x1, self.y1), (self.x0, self.y1)]
        return Rect.from_points ([matrix.apply (x, y) for x, y in corners])


def union_all (rects):
    result = None
    for r in rects:
        if r is not None:
            result = r if result is None else result.union (r)
    return result


PATH_TOKEN = re.compile (r"[MmLlHhVvCcSsQqTtAaZz]|" + NUMBER_PATTERN.pattern)


def path_points (d):
    """Returns all end and control points of an SVG path. Their bounding box contains the path."""
    tokens = PATH_TOKEN.findall (d)
    points = []
    x = y = start_x = start_y = 0.0
    command = None
    i = 0

    def take (n):
        nonlocal i
        values = [float (t) for t in tokens[i:i + n]]
        i += n
        return values

    arity = {"M": 2, "L": 2, "T": 2, "H": 1, "V": 1, "C": 6, "S": 4, "Q": 4, "A": 7, "Z": 0}

    while i < len (tokens):
        if tokens[i].isalpha():
            command = tokens[i]
            i += 1
            if command in "Zz":
                x, y = start_x, start_y
                continue
        if command is None:
            break

        upper = command.upper()
        relative = command.islower()
        values = take (arity[upper])
        if len (values) < arity[upper]:
            break

        ox, oy = (x, y) if relative else (0.0, 0.0)

        if upper == "H":
            x = values[0] + (x if relative else 0.0)
            points.append ((x, y))
        elif upper == "V":
            y = values[0] + (y if relative else 0.0)
            points.append ((x, y))
        elif upper == "A":
            rx, ry = abs (values[0]), abs (values[1])
            x, y = values[5] + ox, values[6] + oy
            points.extend ([(x - rx, y - ry), (x + rx, y + ry)])
        else:
            for j in range (0, len (values), 2):
                points.append ((values[j] + ox, values[j + 1] + oy))
            x, y = points[-1]

        if upper == "M":
            start_x, start_y = x, y
            command = "l" if relative else "L"   # Further coordinate pairs after a moveto are lineto commands

    return points

#=======================================================================================================================
# Reading the XD document


def sanitise_id (name):
    replacements = {"ä": "ae", "ö": "oe", "ü": "ue", "Ä": "Ae", "Ö": "Oe", "Ü": "Ue", "ß": "ss"}
    for original, replacement in replacements.items():
        name = name.replace (original, replacement)
    name = re.sub (r"[^A-Za-z0-9_-]", "_", name.strip())
    return name if name and not name[0].isdigit() else "_" + name


def children_of (node):
    for key in ("group", "artboard"):
        if isinstance (node.get (key), dict):
            return node[key].get ("children", [])
    return []


def load_artboards (xd_path):
    """Returns a list of artboards: dicts with name, x, y, width, height, node and resources."""
    with zipfile.ZipFile (xd_path) as archive:
        resources = json.loads (archive.read ("resources/graphics/graphicContent.agc"))
        artboard_infos = resources.get ("artboards", {})
        artboards = []

        for entry in sorted (archive.namelist()):
            match = re.fullmatch (r"artwork/artboard-([^/]+)/graphics/graphicContent\.agc", entry)
            if not match:
                continue

            artboard_id = match.group (1)
            info = artboard_infos.get (artboard_id, {})
            content = json.loads (archive.read (entry))
            nodes = [n for n in content.get ("children", []) if n.get ("type") == "artboard"]

            if not nodes:
                continue

            artboards.append ({"name":      info.get ("name", artboard_id),
                               "x":         info.get ("x", 0),
                               "y":         info.get ("y", 0),
                               "width":     info.get ("width", 0),
                               "height":    info.get ("height", 0),
                               "node":      nodes[0],
                               "resources": resources.get ("resources", {})})
        return artboards

#=======================================================================================================================
# Conversion


class LayerFilter:
    """Decides which layers are visible, taking --show and --hide patterns into account."""

    def __init__ (self, show, hide, show_all):
        self.show = [p.split ("/") for p in show]
        self.hide = [p.split ("/") for p in hide]
        self.show_all = show_all

    @staticmethod
    def _matches (pattern, path):
        """A pattern like 'Bypass_On/Knopf_*' matches if it equals the end of the layer path."""
        if len (pattern) > len (path):
            return False
        return all (fnmatch.fnmatchcase (name, p) for name, p in zip (path[-len (pattern):], pattern))

    def is_visible (self, node, path):
        if any (self._matches (p, path) for p in self.hide):
            return False
        if self.show_all or any (self._matches (p, path) for p in self.show):
            return True
        return node.get ("visible", True)


class Converter:
    def __init__ (self, layer_filter, resources, keep_hidden):
        self.layer_filter = layer_filter
        self.resources = resources
        self.keep_hidden = keep_hidden
        self.defs = []
        self.used_ids = set()

    #==================================================================================================================
    # Ids

    def unique_id (self, name, parent_id=None):
        """Uses the plain layer name if possible, otherwise prefixes the parent id, then appends a counter."""
        base = sanitise_id (name)
        candidates = [base] + ([f"{parent_id}__{base}"] if parent_id else [])

        for candidate in candidates:
            if candidate not in self.used_ids:
                self.used_ids.add (candidate)
                return candidate

        counter = 2
        while f"{candidates[-1]}-{counter}" in self.used_ids:
            counter += 1
        result = f"{candidates[-1]}-{counter}"
        self.used_ids.add (result)
        return result

    #==================================================================================================================
    # Paint

    @staticmethod
    def colour (c):
        """Returns (hex colour, alpha) for an XD colour."""
        if c is None:
            return "#000", 1.0
        if c.get ("mode", "RGB") != "RGB":
            warn (f"unsupported colour mode {c.get ('mode')}, using black")
            return "#000", c.get ("alpha", 1.0)
        v = c.get ("value", {})
        return "#{:02x}{:02x}{:02x}".format (round (v.get ("r", 0)), round (v.get ("g", 0)), round (v.get ("b", 0))), \
               c.get ("alpha", 1.0)

    def gradient_def (self, gradient, gradient_id):
        resources = gradient.get ("meta", {}).get ("ux", {}).get ("gradientResources")
        if resources is None and "ref" in gradient:
            resources = self.resources.get ("gradients", {}).get (gradient["ref"])
        if resources is None:
            warn (f"gradient {gradient_id} has no stops, filling with black")
            return False

        kind = resources.get ("type", "linear")
        units = "userSpaceOnUse" if gradient.get ("units") == "userSpaceOnUse" else "objectBoundingBox"
        attrs = {"id": gradient_id, "gradientUnits": units}

        if kind == "radial":
            for key in ("cx", "cy", "r", "fx", "fy"):
                if key in gradient:
                    attrs[key] = fmt (gradient[key])
            tag = "radialGradient"
        else:
            for key in ("x1", "y1", "x2", "y2"):
                attrs[key] = fmt (gradient.get (key, 0))
            tag = "linearGradient"

        transform = Matrix.from_xd (gradient.get ("transform")).to_svg()
        if transform:
            attrs["gradientTransform"] = transform

        lines = [f"<{tag}{attributes (attrs)}>"]
        for stop in resources.get ("stops", []):
            colour, alpha = self.colour (stop.get ("color"))
            stop_attrs = {"offset": fmt (stop.get ("offset", 0)), "stop-color": colour}
            if alpha < 1:
                stop_attrs["stop-opacity"] = fmt (alpha)
            lines.append (f"  <stop{attributes (stop_attrs)}/>")
        lines.append (f"</{tag}>")

        self.defs.append (lines)
        return True

    def paint (self, paint, kind, element_id):
        """Returns the SVG attributes for a fill or stroke paint. kind is 'fill' or 'stroke'."""
        paint_type = (paint or {}).get ("type", "none")

        if paint_type == "solid":
            colour, alpha = self.colour (paint.get ("color"))
            result = {kind: colour}
            if alpha < 1:
                result[f"{kind}-opacity"] = fmt (alpha)
            return result

        if paint_type == "gradient":
            gradient_id = self.unique_id (f"{element_id}-{kind}")
            if self.gradient_def (paint.get ("gradient", {}), gradient_id):
                return {kind: f"url(#{gradient_id})"}
            return {kind: "#000"}

        if paint_type != "none":
            warn (f"unsupported {kind} type '{paint_type}' on {element_id}")
        return {kind: "none"}

    #==================================================================================================================
    # Shapes

    @staticmethod
    def corner_radii (shape):
        r = shape.get ("r", 0)
        radii = list (r) if isinstance (r, list) else [r] * 4
        limit = min (shape.get ("width", 0), shape.get ("height", 0)) / 2
        return [max (0.0, min (float (v), limit)) for v in radii]

    @staticmethod
    def rounded_rect_path (x, y, w, h, radii):
        tl, tr, br, bl = radii
        return (f"M{fmt (x + tl)},{fmt (y)} H{fmt (x + w - tr)} A{fmt (tr)},{fmt (tr)} 0 0 1 {fmt (x + w)},{fmt (y + tr)} "
                f"V{fmt (y + h - br)} A{fmt (br)},{fmt (br)} 0 0 1 {fmt (x + w - br)},{fmt (y + h)} "
                f"H{fmt (x + bl)} A{fmt (bl)},{fmt (bl)} 0 0 1 {fmt (x)},{fmt (y + h - bl)} "
                f"V{fmt (y + tl)} A{fmt (tl)},{fmt (tl)} 0 0 1 {fmt (x + tl)},{fmt (y)} Z")

    def geometry (self, shape, inset=0.0):
        """Returns (tag, attributes) for a shape. inset > 0 shrinks and < 0 grows it, used for stroke alignment."""
        shape_type = shape.get ("type")

        if shape_type == "rect":
            x, y = shape.get ("x", 0) + inset, shape.get ("y", 0) + inset
            w, h = shape.get ("width", 0) - 2 * inset, shape.get ("height", 0) - 2 * inset
            radii = [max (0.0, r - inset) for r in self.corner_radii (shape)]

            if len (set (radii)) > 1:
                return "path", {"d": self.rounded_rect_path (x, y, w, h, radii)}

            attrs = {"x": fmt (x), "y": fmt (y), "width": fmt (w), "height": fmt (h)}
            if radii[0] > 0:
                attrs["rx"] = fmt (radii[0])
            return "rect", {k: v for k, v in attrs.items() if not (k in ("x", "y") and v == "0")}

        if shape_type == "circle":
            return "circle", {"cx": fmt (shape.get ("cx", 0)), "cy": fmt (shape.get ("cy", 0)),
                              "r": fmt (shape.get ("r", 0) - inset)}

        if shape_type == "ellipse":
            return "ellipse", {"cx": fmt (shape.get ("cx", 0)), "cy": fmt (shape.get ("cy", 0)),
                               "rx": fmt (shape.get ("rx", 0) - inset), "ry": fmt (shape.get ("ry", 0) - inset)}

        if shape_type == "line":
            return "line", {"x1": fmt (shape.get ("x1", 0)), "y1": fmt (shape.get ("y1", 0)),
                            "x2": fmt (shape.get ("x2", 0)), "y2": fmt (shape.get ("y2", 0))}

        if shape_type in ("path", "compound"):
            attrs = {"d": round_numbers_in (shape.get ("path", ""))}
            if shape_type == "compound":
                # XD stores the already resolved outline of boolean shapes. Its sub paths never overlap, so
                # even-odd filling reproduces the holes regardless of the sub path winding directions
                attrs["fill-rule"] = "evenodd"
            return "path", attrs

        warn (f"unsupported shape type '{shape_type}'")
        return None, None

    @staticmethod
    def geometry_bounds (shape):
        """The bounding box of a shape's geometry in its local coordinates, without stroke."""
        shape_type = shape.get ("type")
        if shape_type == "rect":
            x, y = shape.get ("x", 0), shape.get ("y", 0)
            return Rect (x, y, x + shape.get ("width", 0), y + shape.get ("height", 0))
        if shape_type in ("circle", "ellipse"):
            rx = shape.get ("rx", shape.get ("r", 0))
            ry = shape.get ("ry", shape.get ("r", 0))
            cx, cy = shape.get ("cx", 0), shape.get ("cy", 0)
            return Rect (cx - rx, cy - ry, cx + rx, cy + ry)
        if shape_type == "line":
            return Rect.from_points ([(shape.get ("x1", 0), shape.get ("y1", 0)), (shape.get ("x2", 0), shape.get ("y2", 0))])
        if shape_type in ("path", "compound"):
            return Rect.from_points (path_points (shape.get ("path", "")))
        return None

    @staticmethod
    def visible_stroke (style):
        stroke = style.get ("stroke")
        if not stroke or stroke.get ("type", "none") == "none" or stroke.get ("width", 0) <= 0:
            return None
        return stroke

    def stroke_attributes (self, stroke, element_id, width):
        attrs = self.paint (stroke, "stroke", element_id)
        attrs["stroke-width"] = fmt (width)
        caps = {"round": "round", "square": "square", "butt": "butt"}
        joins = {"round": "round", "bevel": "bevel", "miter": "miter"}
        if stroke.get ("cap") in caps:
            attrs["stroke-linecap"] = caps[stroke["cap"]]
        if stroke.get ("join") in joins:
            attrs["stroke-linejoin"] = joins[stroke["join"]]
        if "miterLimit" in stroke:
            attrs["stroke-miterlimit"] = fmt (stroke["miterLimit"])
        if stroke.get ("dash"):
            attrs["stroke-dasharray"] = " ".join (fmt (v) for v in stroke["dash"])
            if "dashOffset" in stroke:
                attrs["stroke-dashoffset"] = fmt (stroke["dashOffset"])
        return attrs

    #==================================================================================================================
    # Effects

    @staticmethod
    def effects (style):
        """Returns (list of drop shadows, object blur amount) of the visible effects of a style."""
        shadows, blur = [], 0.0
        for effect in style.get ("filters", []):
            if not effect.get ("visible", True):
                continue
            params = effect.get ("params", {})
            if effect.get ("type") == "dropShadow":
                shadows += [s for s in params.get ("dropShadows", []) if s.get ("visible", True)]
            elif effect.get ("type") == "uxdesign#blur":
                if params.get ("backgroundEffect"):
                    warn ("background blur is not supported and was left out")
                else:
                    blur = float (params.get ("blurAmount", 0))
            else:
                warn (f"unsupported effect '{effect.get ('type')}'")
        return shadows, blur

    @staticmethod
    def effect_bounds (content, shadows, blur):
        """Grows content bounds to contain shadows and blur, the same way XD computes filter regions."""
        if content is None:
            return None
        result = content
        for s in shadows:
            result = result.union (content.translated (s.get ("dx", 0), s.get ("dy", 0)).expanded (3 * s.get ("r", 0)))
        return result.expanded (3 * blur) if blur > 0 else result

    def filter_def (self, element_id, shadows, blur, content):
        region = self.effect_bounds (content, shadows, blur)
        if region is None:
            return None

        filter_id = self.unique_id (f"{element_id}-filter")
        lines = [f"<filter{attributes ({'id': filter_id, 'x': fmt (region.x0), 'y': fmt (region.y0), 'width': fmt (region.width), 'height': fmt (region.height), 'filterUnits': 'userSpaceOnUse', 'color-interpolation-filters': 'sRGB'})}>"]

        merge_inputs = []
        for index, s in enumerate (shadows):
            colour, alpha = self.colour (s.get ("color"))
            flood = {"flood-color": colour}
            if alpha < 1:
                flood["flood-opacity"] = fmt (alpha)
            lines += [f"  <feOffset in=\"SourceAlpha\" dx=\"{fmt (s.get ('dx', 0))}\" dy=\"{fmt (s.get ('dy', 0))}\" result=\"offset{index}\"/>",
                      f"  <feGaussianBlur in=\"offset{index}\" stdDeviation=\"{fmt (s.get ('r', 0))}\" result=\"blur{index}\"/>",
                      f"  <feFlood{attributes (flood)}/>",
                      f"  <feComposite operator=\"in\" in2=\"blur{index}\" result=\"shadow{index}\"/>"]
            merge_inputs.insert (0, f"shadow{index}")

        source = "SourceGraphic"
        if shadows:
            lines.append ("  <feMerge result=\"shadowed\">")
            lines += [f"    <feMergeNode in=\"{name}\"/>" for name in merge_inputs + ["SourceGraphic"]]
            lines.append ("  </feMerge>")
            source = "shadowed"

        if blur > 0:
            lines.append (f"  <feGaussianBlur in=\"{source}\" stdDeviation=\"{fmt (blur)}\"/>")

        lines.append ("</filter>")
        self.defs.append (lines)
        return filter_id

    def clip_def (self, element_id, clip_resources):
        clip_id = self.unique_id (f"{element_id}-clip")
        lines = [f"<clipPath id=\"{clip_id}\">"]
        for child in clip_resources.get ("children", []):
            if child.get ("type") != "shape":
                warn (f"unsupported clip mask element '{child.get ('type')}' in {element_id}")
                continue
            tag, attrs = self.geometry (child.get ("shape", {}))
            if tag is None:
                continue
            transform = Matrix.from_xd (child.get ("transform")).to_svg()
            if transform:
                attrs["transform"] = transform
            lines.append (f"  <{tag}{attributes (attrs)}/>")
        lines.append ("</clipPath>")
        self.defs.append (lines)
        return clip_id

    #==================================================================================================================
    # Bounds

    def content_bounds (self, node, path):
        """The bounds of a node's visible content, in its own coordinates, before effects are applied."""
        node_type = node.get ("type")
        style = node.get ("style") or {}

        if node_type == "shape":
            bounds = self.geometry_bounds (node.get ("shape", {}))
            stroke = self.visible_stroke (style)
            if bounds is not None and stroke is not None:
                factor = {"inside": 0.0, "outside": 1.0}.get (stroke.get ("align"), 0.5)
                bounds = bounds.expanded (stroke.get ("width", 0) * factor)
            return bounds

        bounds = union_all (self.bounds (child, path + [child.get ("name", "")]) for child in children_of (node))
        clip = (node.get ("meta", {}).get ("ux", {}).get ("clipPathResources") or {}).get ("children")
        if bounds is not None and clip:
            clip_bounds = union_all (
                (self.geometry_bounds (c.get ("shape", {})) or Rect (0, 0, 0, 0)).transformed (Matrix.from_xd (c.get ("transform")))
                for c in clip)
            bounds = bounds.intersection (clip_bounds)
        return bounds

    def bounds (self, node, path):
        """The visible bounds of a node including effects, in its parent's coordinates."""
        if not self.layer_filter.is_visible (node, path):
            return None
        shadows, blur = self.effects (node.get ("style") or {})
        local = self.effect_bounds (self.content_bounds (node, path), shadows, blur)
        return local.transformed (Matrix.from_xd (node.get ("transform"))) if local else None

    #==================================================================================================================
    # Elements

    def convert (self, node, path, parent_id, depth, extra_transform=None):
        """Returns the SVG lines for a node and its children."""
        visible = self.layer_filter.is_visible (node, path)
        if not visible and not self.keep_hidden:
            return []

        node_type = node.get ("type")
        if node_type not in ("group", "shape"):
            warn (f"unsupported element type '{node_type}' ({'/'.join (path)}) was left out")
            return []

        name = node.get ("name") or node_type
        element_id = self.unique_id (name, parent_id)
        style = node.get ("style") or {}
        indent = "  " * depth

        matrix = Matrix.from_xd (node.get ("transform"))
        if extra_transform is not None:
            matrix = extra_transform * matrix

        attrs = {"id": element_id}
        if sanitise_id (name) != name:
            attrs["data-name"] = name
        if matrix.to_svg():
            attrs["transform"] = matrix.to_svg()
        if not visible:
            attrs["display"] = "none"
        if "opacity" in style and style["opacity"] < 1:
            attrs["opacity"] = fmt (style["opacity"])

        css = []
        if style.get ("isolation") == "isolate":
            css.append ("isolation:isolate")
        if style.get ("blendMode") and style["blendMode"] not in ("normal", "pass-through"):
            css.append (f"mix-blend-mode:{style['blendMode']}")
        if css:
            attrs["style"] = ";".join (css)

        shadows, blur = self.effects (style)
        if shadows or blur > 0:
            filter_id = self.filter_def (element_id, shadows, blur, self.content_bounds (node, path))
            if filter_id:
                attrs["filter"] = f"url(#{filter_id})"

        if node_type == "group":
            clip = node.get ("meta", {}).get ("ux", {}).get ("clipPathResources")
            if clip:
                attrs["clip-path"] = f"url(#{self.clip_def (element_id, clip)})"

            lines = [f"{indent}<g{attributes (attrs)}>"]
            for child in children_of (node):
                lines += self.convert (child, path + [child.get ("name", "")], element_id, depth + 1)
            lines.append (f"{indent}</g>")
            return lines

        return self.convert_shape (node, attrs, style, indent)

    def convert_shape (self, node, attrs, style, indent):
        shape = node.get ("shape", {})
        element_id = attrs["id"]
        fill = self.paint (style.get ("fill"), "fill", element_id)
        stroke = self.visible_stroke (style)
        align = (stroke or {}).get ("align", "center")

        tag, geometry = self.geometry (shape)
        if tag is None:
            return []

        if stroke is None or align not in ("inside", "outside"):
            all_attrs = {**attrs, **geometry, **fill}
            if stroke is not None:
                all_attrs.update (self.stroke_attributes (stroke, element_id, stroke["width"]))
            return [f"{indent}<{tag}{attributes (all_attrs)}/>"]

        # SVG strokes are always centred on the outline. Like XD's export, inside and outside strokes of simple
        # shapes are drawn on a copy of the shape that is shrunk or grown by half the stroke width
        width = stroke["width"]
        lines = [f"{indent}<g{attributes (attrs)}>",
                 f"{indent}  <{tag}{attributes ({**geometry, **fill})}/>"]
        stroke_attrs = {**self.stroke_attributes (stroke, element_id, width), "fill": "none"}

        if shape.get ("type") in ("rect", "circle", "ellipse"):
            stroke_tag, stroke_geometry = self.geometry (shape, inset=width / 2 if align == "inside" else -width / 2)
            lines.append (f"{indent}  <{stroke_tag}{attributes ({**stroke_geometry, **stroke_attrs})}/>")
        elif align == "inside":
            # Clip a double width stroke to the shape, so only its inner half remains
            clip_id = self.unique_id (f"{element_id}-stroke-clip")
            self.defs.append ([f"<clipPath id=\"{clip_id}\">", f"  <{tag}{attributes (geometry)}/>", "</clipPath>"])
            stroke_attrs["stroke-width"] = fmt (2 * width)
            lines.append (f"{indent}  <{tag}{attributes ({**geometry, **stroke_attrs, 'clip-path': f'url(#{clip_id})'})}/>")
        else:
            # Mask out the inside of a double width stroke, so only its outer half remains
            region = (self.geometry_bounds (shape) or Rect (0, 0, 0, 0)).expanded (2 * width)
            mask_id = self.unique_id (f"{element_id}-stroke-mask")
            self.defs.append ([f"<mask id=\"{mask_id}\" maskUnits=\"userSpaceOnUse\" x=\"{fmt (region.x0)}\" y=\"{fmt (region.y0)}\" width=\"{fmt (region.width)}\" height=\"{fmt (region.height)}\">",
                               f"  <rect x=\"{fmt (region.x0)}\" y=\"{fmt (region.y0)}\" width=\"{fmt (region.width)}\" height=\"{fmt (region.height)}\" fill=\"#fff\"/>",
                               f"  <{tag}{attributes ({**geometry, 'fill': '#000'})}/>",
                               "</mask>"])
            stroke_attrs["stroke-width"] = fmt (2 * width)
            lines.append (f"{indent}  <{tag}{attributes ({**geometry, **stroke_attrs, 'mask': f'url(#{mask_id})'})}/>")

        lines.append (f"{indent}</g>")
        return lines


def attributes (attrs):
    return "".join (f" {key}={quoteattr (str (value))}" for key, value in attrs.items())

#=======================================================================================================================
# Command line


def find_layers (node, pattern, path, transform):
    """Yields (node, path, accumulated parent transform) for all layers matching a slash separated pattern."""
    for child in children_of (node):
        child_path = path + [child.get ("name", "")]
        if LayerFilter._matches (pattern, child_path):
            yield child, child_path, transform
        else:
            yield from find_layers (child, pattern, child_path, transform * Matrix.from_xd (child.get ("transform")))


def print_tree (node, layer_filter, path=None, depth=0):
    path = path or []
    for child in children_of (node):
        child_path = path + [child.get ("name", "")]
        hidden = "" if layer_filter.is_visible (child, child_path) else "  (hidden)"
        kind = child.get ("type")
        if kind == "shape":
            kind = child.get ("shape", {}).get ("type", kind)
        print (f"{'  ' * depth}{child.get ('name', '')}  [{kind}]{hidden}")
        if child.get ("type") == "group":
            print_tree (child, layer_filter, child_path, depth + 1)


def main():
    parser = argparse.ArgumentParser (
        description="Convert an Adobe XD artboard to SVG without Adobe XD.",
        epilog="Layer patterns are slash separated layer names and may use * wildcards. They match the end of a "
               "layer's path, e.g. 'Knopf_HP' or 'Bypass_On/Knopf_*'.")
    parser.add_argument ("xd_file", help="the .xd file to read")
    parser.add_argument ("-o", "--output", help="the SVG file to write, stdout if omitted")
    parser.add_argument ("--artboard", help="name of the artboard to convert, needed if the file has more than one")
    parser.add_argument ("--list", action="store_true", help="print the layer tree and exit")
    parser.add_argument ("--root", action="append", default=[], metavar="PATTERN",
                         help="only export these layers (repeatable), keeping their position on the artboard")
    parser.add_argument ("--show", action="append", default=[], metavar="PATTERN", help="make hidden layers visible (repeatable)")
    parser.add_argument ("--hide", action="append", default=[], metavar="PATTERN", help="hide layers (repeatable)")
    parser.add_argument ("--show-all", action="store_true", help="make all hidden layers visible")
    parser.add_argument ("--keep-hidden", action="store_true",
                         help="write hidden layers with display=\"none\" instead of leaving them out, e.g. to show them from code")
    parser.add_argument ("--crop", action="store_true", help="fit the SVG canvas to the visible content instead of the artboard")
    parser.add_argument ("--background", action="store_true", help="fill the canvas with the artboard's background colour")
    parser.add_argument ("--precision", type=int, default=3, help="decimal places of numbers in the output (default 3)")
    args = parser.parse_args()

    global PRECISION
    PRECISION = args.precision

    artboards = load_artboards (args.xd_file)
    if args.artboard:
        artboards = [a for a in artboards if a["name"] == args.artboard]
    if len (artboards) != 1:
        names = ", ".join (repr (a["name"]) for a in load_artboards (args.xd_file))
        sys.exit (f"error: select one artboard with --artboard. Available: {names}")
    artboard = artboards[0]

    layer_filter = LayerFilter (args.show, args.hide, args.show_all)

    if args.list:
        print_tree (artboard["node"], layer_filter)
        return

    converter = Converter (layer_filter, artboard["resources"], args.keep_hidden)

    # The layers' transforms are relative to the pasteboard, so move the artboard's origin to (0, 0)
    origin = Matrix.translation (-artboard["x"], -artboard["y"])

    if args.root:
        roots = []
        for pattern in args.root:
            found = list (find_layers (artboard["node"], pattern.split ("/"), [], origin))
            if not found:
                sys.exit (f"error: no layer matches '{pattern}'. Use --list to see all layers.")
            roots += found
    else:
        roots = [(child, [child.get ("name", "")], origin) for child in children_of (artboard["node"])]

    body = []
    for node, path, transform in roots:
        body += converter.convert (node, path, None, 1, transform)

    if args.crop:
        root_bounds = [(converter.bounds (node, path), transform) for node, path, transform in roots]
        visible = union_all (bounds.transformed (transform) for bounds, transform in root_bounds if bounds)
        if visible is None:
            sys.exit ("error: nothing visible to export")
        view = Rect (math.floor (visible.x0), math.floor (visible.y0), math.ceil (visible.x1), math.ceil (visible.y1))
    else:
        view = Rect (0, 0, artboard["width"], artboard["height"])

    # Creating the background paint may add a gradient definition, so this has to happen before writing the defs
    background = []
    if args.background:
        fill = converter.paint ((artboard["node"].get ("style") or {}).get ("fill"), "fill", "artboard")
        background.append (f"  <rect{attributes ({'x': fmt (view.x0), 'y': fmt (view.y0), 'width': fmt (view.width), 'height': fmt (view.height), **fill})}/>")

    lines = [f"<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{fmt (view.width)}\" height=\"{fmt (view.height)}\" "
             f"viewBox=\"{fmt (view.x0)} {fmt (view.y0)} {fmt (view.width)} {fmt (view.height)}\">",
             f"  <!-- Generated by xd2svg.py from artboard {artboard['name']!r}. Do not edit, regenerate instead. -->"]

    if converter.defs:
        lines.append ("  <defs>")
        for definition in converter.defs:
            lines += [f"    {line}" for line in definition]
        lines.append ("  </defs>")

    lines += background
    lines += body
    lines.append ("</svg>")

    output = "\n".join (lines) + "\n"
    if args.output:
        with open (args.output, "w", encoding="utf-8") as f:
            f.write (output)
    else:
        sys.stdout.write (output)


if __name__ == "__main__":
    main()
