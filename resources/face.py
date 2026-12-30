"""Draw the watchface into the active paint layer of the active Krita document.

In Krita, open this file with Tools > Scripts > Scripter and press Run.
The active document must be 260x260 with RGBA/U8 pixels, and the selected
layer must be an unlocked paint layer at the document origin. Its contents
are replaced with the rendered watchface.
"""

import math

from PyQt6.QtCore import QByteArray, QPointF, QRectF, Qt
from PyQt6.QtGui import QColor, QImage, QPainter, QPen, QPolygonF

_IMAGE_FORMAT = QImage.Format.Format_ARGB32
_ANTIALIASING = QPainter.RenderHint.Antialiasing
_TEXT_ANTIALIASING = QPainter.RenderHint.TextAntialiasing
_IGNORE_ASPECT_RATIO = Qt.AspectRatioMode.IgnoreAspectRatio
_SMOOTH_TRANSFORMATION = Qt.TransformationMode.SmoothTransformation
_FLAT_CAP = Qt.PenCapStyle.FlatCap
_MITER_JOIN = Qt.PenJoinStyle.MiterJoin
_NO_PEN = Qt.PenStyle.NoPen
_NO_BRUSH = Qt.BrushStyle.NoBrush

from krita import Krita


# ---------------------------------------------------------------------------
# Constants
# ---------------------------------------------------------------------------

# Canvas
IMAGE_WIDTH = 260
IMAGE_HEIGHT = 260
RENDER_SCALE = 8  # supersampling factor for antialiasing
BACKGROUND_COLOR = "#000000"
COLOR = "#AAAAFF"

# Minute markings: start at the outer ring and also end at the image edge.
MINUTE_MARK_COUNT = 60
MINUTE_MARK_STEP = 6.0  # degrees
MINUTE_MARK_DISTANCE = 125
MINUTE_MARK_LENGTH = 5
MINUTE_MARK_THICKNESS = 1

# Hour markings: 12 ticks on the outer ring, 30 degrees apart. They overlap
# and replace the minute markings at each hour, and end at the image edge.
HOUR_MARK_COUNT = 12
HOUR_MARK_STEP = 30.0  # degrees
HOUR_MARK_DISTANCE = 120
HOUR_MARK_LENGTH = 10
HOUR_MARK_THICKNESS = 3

# Hour marking text: distance is to the centre of each label.
# Even hours use custom pixel-grid Roman numeral glyphs; odd hours use a short
# radial line. The glyphs are rasterized directly at 1x without antialiasing,
# so their stroke widths are integer pixel counts.
HOUR_TEXT_DISTANCE = 100
HOUR_TEXT_CAP_HEIGHT = 18  # pixels
HOUR_TEXT_STROKE_WIDTH = 3  # pixels
HOUR_TEXT_SERIF_WIDTH = 7  # width of the horizontal bars on "I"
HOUR_TEXT_DIAGONAL_WIDTH = 12  # centreline width of "V" and "X"
HOUR_TEXT_LETTER_SPACING = 3  # gap between glyph boxes
HOUR_TEXT_BAR_LENGTH = 24
HOUR_TEXT_BAR_THICKNESS = 2
HOUR_TEXT = [
    "XII", "|", "II", "|", "IV", "|", "VI", "|", "VIII", "|", "X", "|",
]

# Four subareas (north: date box, east/south/west: dials).
# This is the distance from the canvas centre to each subarea's centre.
# Keep in sync with src/c/dials.c (north/east/south/west dial centers).
SUBAREA_DISTANCE = 50
NORTH_SUBAREA_ANGLE = 0.0
EAST_SUBAREA_ANGLE = 90.0
SOUTH_SUBAREA_ANGLE = 180.0
WEST_SUBAREA_ANGLE = 270.0

# Eleven-mark subdials with a bottom gap for the subdial icon.
SUBDIAL_MARK_ANGLES = (
    0.0, 30.0, 60.0, 90.0, 120.0, 150.0,
    210.0, 240.0, 270.0, 300.0, 330.0,
)
SUBDIAL_MARK_DISTANCE = 18
SUBDIAL_MARK_LENGTH = 6
SUBDIAL_MARK_THICKNESS = 2
SUBDIAL_ICON_DISTANCE = 20

# 1-bit pixel-art subdial icons, stamped onto the final image at 1:1 scale.
BATTERY_ICON = (
    ".##########.",
    "#..........#",
    "#.####.....#",
    "#.####.....#",
    "#.####.....#",
    "#.####.....#",
    "#..........#",
    ".##########.",
)
MESSAGE_ICON = (
    ".########.",
    "#........#",
    "#........#",
    "#........#",
    "#........#",
    "#........#",
    ".########.",
    "..###.....",
    "..##......",
    "..#.......",
)
FOOTSTEPS_ICON = (
    "......##",
    ".....###",
    ".....###",
    "##....#.",
    "###...#.",
    "###..##.",
    ".#...##.",
    ".#...###",
    ".##..###",
    ".##..##.",
    "###.....",
    "###.....",
    ".##.....",
)
SUBDIAL_ANGLES = (
    EAST_SUBAREA_ANGLE,
    SOUTH_SUBAREA_ANGLE,
    WEST_SUBAREA_ANGLE,
)
SUBDIAL_ICONS = (
    (EAST_SUBAREA_ANGLE, BATTERY_ICON),
    (SOUTH_SUBAREA_ANGLE, MESSAGE_ICON),
    (WEST_SUBAREA_ANGLE, FOOTSTEPS_ICON),
)

# North date box outline (no text is drawn inside it). Keep its width and
# horizontal placement aligned with src/c/dials.c, but do not copy the date
# text box's y coordinate or height from that file.
DATE_BOX_WIDTH = 40
DATE_BOX_HEIGHT = 15
DATE_BOX_TOP_OFFSET = 0
DATE_BOX_THICKNESS = 1


# ---------------------------------------------------------------------------
# Drawing helpers
# ---------------------------------------------------------------------------

def _polar_point(center, distance, angle_degrees):
    """Return a point at a compass angle: 0 is up, increasing clockwise."""
    angle = math.radians(angle_degrees)
    return QPointF(
        center.x() + distance * math.sin(angle),
        center.y() - distance * math.cos(angle),
    )


def _draw_mark(painter, center, angle_degrees, distance, length, thickness, color):
    start = _polar_point(center, distance, angle_degrees)
    end = _polar_point(center, distance + length, angle_degrees)

    pen = QPen(color)
    pen.setWidthF(thickness)
    pen.setCapStyle(_FLAT_CAP)
    painter.setPen(pen)
    painter.drawLine(start, end)


def _draw_pixel_icon(image, center, color, rows):
    """Stamp a '#' pixel-art icon centred on center."""
    width = len(rows[0])
    height = len(rows)
    left = int(round(center.x())) - (width + 1) // 2
    top = int(round(center.y())) - (height + 1) // 2
    pixel = color.rgb()
    for row_index, row in enumerate(rows):
        for column_index, cell in enumerate(row):
            if cell == "#":
                image.setPixel(
                    left + column_index, top + row_index, pixel
                )


def _hour_glyph_polygons(glyph):
    """Return (polygons, glyph width) for a custom stroke glyph.

    Every stroke has a constant horizontal thickness and flat horizontal
    caps, so aliased rasterization produces consistent pixel edges.
    Coordinates are centred on the glyph box; y spans the cap height.
    """
    half_height = HOUR_TEXT_CAP_HEIGHT / 2.0
    half_stroke = HOUR_TEXT_STROKE_WIDTH / 2.0
    if glyph == "I":
        half_serif = HOUR_TEXT_SERIF_WIDTH / 2.0
        top_inner = -half_height + HOUR_TEXT_STROKE_WIDTH
        bottom_inner = half_height - HOUR_TEXT_STROKE_WIDTH
        return (
            (
                [(-half_serif, -half_height), (half_serif, -half_height),
                 (half_serif, top_inner), (-half_serif, top_inner)],
                [(-half_stroke, top_inner), (half_stroke, top_inner),
                 (half_stroke, bottom_inner), (-half_stroke, bottom_inner)],
                [(-half_serif, bottom_inner), (half_serif, bottom_inner),
                 (half_serif, half_height), (-half_serif, half_height)],
            ),
            HOUR_TEXT_SERIF_WIDTH,
        )

    half_width = HOUR_TEXT_DIAGONAL_WIDTH / 2.0
    if glyph == "V":
        return (
            (
                [(-half_width - half_stroke, -half_height),
                 (-half_width + half_stroke, -half_height),
                 (half_stroke, half_height), (-half_stroke, half_height)],
                [(half_width - half_stroke, -half_height),
                 (half_width + half_stroke, -half_height),
                 (half_stroke, half_height), (-half_stroke, half_height)],
            ),
            HOUR_TEXT_DIAGONAL_WIDTH + HOUR_TEXT_STROKE_WIDTH,
        )
    if glyph == "X":
        return (
            (
                [(-half_width - half_stroke, -half_height),
                 (-half_width + half_stroke, -half_height),
                 (half_width + half_stroke, half_height),
                 (half_width - half_stroke, half_height)],
                [(half_width - half_stroke, -half_height),
                 (half_width + half_stroke, -half_height),
                 (-half_width + half_stroke, half_height),
                 (-half_width - half_stroke, half_height)],
            ),
            HOUR_TEXT_DIAGONAL_WIDTH + HOUR_TEXT_STROKE_WIDTH,
        )
    raise ValueError("Unsupported hour glyph: {}".format(glyph))


def _layout_hour_text(text):
    """Lay out custom stroke glyphs centred horizontally around zero."""
    polygons = []
    cursor_x = 0.0
    for index, glyph in enumerate(text):
        glyph_polygons, width = _hour_glyph_polygons(glyph)
        center_x = cursor_x + width / 2.0
        for polygon in glyph_polygons:
            polygons.append([(center_x + x, y) for x, y in polygon])
        cursor_x += width
        if index + 1 < len(text):
            cursor_x += HOUR_TEXT_LETTER_SPACING
    return polygons, cursor_x


def _draw_hour_text(painter, center, text, color, angle_degrees):
    polygons, width = _layout_hour_text(text)
    painter.save()
    painter.translate(center.x(), center.y())
    painter.rotate(angle_degrees)
    painter.setPen(_NO_PEN)
    painter.setBrush(color)
    for polygon in polygons:
        painter.drawPolygon(
            QPolygonF(
                [QPointF(x - width / 2.0, y) for x, y in polygon]
            )
        )
    painter.restore()


def _snap_to_palette(image, color, background_color):
    """Keep only background and foreground colors after supersampling."""
    result = QImage(image.size(), _IMAGE_FORMAT)
    result.fill(QColor(background_color))
    threshold = (color.red() + color.green() + color.blue()) / 2.0
    for y in range(image.height()):
        for x in range(image.width()):
            pixel = QColor(image.pixel(x, y))
            if pixel.red() + pixel.green() + pixel.blue() > threshold:
                result.setPixel(x, y, color.rgb())
    return result


# ---------------------------------------------------------------------------
# Drawing
# ---------------------------------------------------------------------------

def draw_hour_markings(painter, center, color, count, angle_step,
                       distance, length, thickness):
    """Draw the outer hour ticks."""
    for index in range(count):
        _draw_mark(
            painter, center, index * angle_step,
            distance, length, thickness, color,
        )


def draw_minute_markings(painter, center, color, count, angle_step,
                         distance, length, thickness):
    """Draw the outer minute ticks."""
    for index in range(count):
        _draw_mark(
            painter, center, index * angle_step,
            distance, length, thickness, color,
        )


def draw_hour_bars(painter, center, color, labels, angle_step, distance):
    """Draw the odd-hour radial bars."""
    for index, label in enumerate(labels):
        if label != "|":
            continue
        angle = index * angle_step
        _draw_mark(
            painter, center, angle,
            distance - HOUR_TEXT_BAR_LENGTH / 2.0,
            HOUR_TEXT_BAR_LENGTH, HOUR_TEXT_BAR_THICKNESS, color,
        )


def draw_hour_labels(image, center, color, labels, angle_step, distance):
    """Rasterize the hour numerals onto the final 1-bit image without AA."""
    painter = QPainter(image)
    try:
        painter.setRenderHint(_ANTIALIASING, False)
        for index, label in enumerate(labels):
            if label == "|":
                continue
            angle = index * angle_step
            label_center = _polar_point(center, distance, angle)
            # Snap each label to an integer pixel centre so all labels share
            # a stable rasterization phase.
            snapped_center = QPointF(
                round(label_center.x()), round(label_center.y())
            )
            _draw_hour_text(painter, snapped_center, label, color, angle)
    finally:
        painter.end()


def draw_subdials(painter, center, color, subarea_distance, subarea_angles,
                  mark_angles, mark_distance, mark_length, mark_thickness):
    """Draw the east, south and west subdial rings."""
    for subarea_angle in subarea_angles:
        dial_center = _polar_point(center, subarea_distance, subarea_angle)
        for mark_angle in mark_angles:
            _draw_mark(
                painter, dial_center, mark_angle,
                mark_distance, mark_length, mark_thickness, color,
            )


def draw_subdial_icons(image, center, color, subarea_distance, icons,
                       icon_distance):
    """Stamp the subdial icons directly onto the final 1-bit image."""
    for subarea_angle, rows in icons:
        dial_center = _polar_point(center, subarea_distance, subarea_angle)
        icon_center = QPointF(
            dial_center.x(), dial_center.y() + icon_distance
        )
        _draw_pixel_icon(image, icon_center, color, rows)


def draw_date_box(painter, center, color, subarea_angle, subarea_distance,
                  width, height, top_offset, thickness):
    """Draw the outline box for the date in the northern subarea."""
    north_center = _polar_point(center, subarea_distance, subarea_angle)
    date_box = QRectF(
        north_center.x() - width / 2.0,
        north_center.y() + top_offset,
        width,
        height,
    )
    pen = QPen(color)
    pen.setWidthF(thickness)
    pen.setJoinStyle(_MITER_JOIN)
    painter.setPen(pen)
    painter.setBrush(_NO_BRUSH)
    # Align the 1 px stroke to the pixel grid while keeping the same
    # outer 42x15 footprint and black interior.
    painter.drawRect(date_box.adjusted(0.5, 0.5, -0.5, -0.5))


# ---------------------------------------------------------------------------
# Krita integration
# ---------------------------------------------------------------------------

def _qimage_as_krita_pixels(image):
    # Krita's RGBA/U8 paint layers store bytes in BGRA order on little-endian
    # systems, which matches QImage.Format_ARGB32.
    image = image.convertToFormat(_IMAGE_FORMAT)
    size = image.sizeInBytes() if hasattr(image, "sizeInBytes") else image.byteCount()
    pointer = image.bits()
    pointer.setsize(size)
    return QByteArray(pointer.asstring())


def draw_into_active_layer(image):
    """Replace the selected layer of the active Krita document with image."""
    app = Krita.instance()
    document = app.activeDocument()
    if document is None:
        raise RuntimeError("No document is open in Krita.")

    if document.width() != IMAGE_WIDTH or document.height() != IMAGE_HEIGHT:
        raise RuntimeError(
            "The active document must be {}x{}, but it is {}x{}.".format(
                IMAGE_WIDTH, IMAGE_HEIGHT, document.width(), document.height()
            )
        )
    if document.colorModel() != "RGBA" or document.colorDepth() != "U8":
        raise RuntimeError(
            "The active document must use the RGBA/U8 color space."
        )

    layer = document.activeNode()
    if layer is None:
        raise RuntimeError("No layer is selected in the active document.")
    if layer.type() != "paintlayer":
        raise RuntimeError(
            "The selected layer must be a paint layer (selected type: {}).".format(
                layer.type()
            )
        )
    if layer.locked():
        raise RuntimeError("The selected paint layer is locked.")
    position = layer.position()
    if position.x() != 0 or position.y() != 0:
        raise RuntimeError(
            "The selected paint layer must be at the document origin "
            "(its position is {}, {}).".format(position.x(), position.y())
        )

    pixels = _qimage_as_krita_pixels(image)
    result = layer.setPixelData(
        pixels, 0, 0, IMAGE_WIDTH, IMAGE_HEIGHT
    )
    if result is False:
        raise RuntimeError("Krita refused to write pixels to the selected layer.")

    document.refreshProjection()
    document.waitForDone()
    document.setModified(True)


# ---------------------------------------------------------------------------
# Entry point
# ---------------------------------------------------------------------------

def main():
    scale = int(RENDER_SCALE)
    color = QColor(COLOR)
    image = QImage(IMAGE_WIDTH * scale, IMAGE_HEIGHT * scale, _IMAGE_FORMAT)
    image.fill(QColor(BACKGROUND_COLOR))

    painter = QPainter(image)
    try:
        painter.setRenderHint(_ANTIALIASING, True)
        painter.setRenderHint(_TEXT_ANTIALIASING, True)
        painter.scale(scale, scale)
        center = QPointF(IMAGE_WIDTH / 2.0, IMAGE_HEIGHT / 2.0)

        draw_minute_markings(
            painter, center, color,
            MINUTE_MARK_COUNT, MINUTE_MARK_STEP,
            MINUTE_MARK_DISTANCE, MINUTE_MARK_LENGTH,
            MINUTE_MARK_THICKNESS,
        )

        draw_hour_markings(
            painter, center, color,
            HOUR_MARK_COUNT, HOUR_MARK_STEP,
            HOUR_MARK_DISTANCE, HOUR_MARK_LENGTH,
            HOUR_MARK_THICKNESS,
        )

        draw_hour_bars(
            painter, center, color, HOUR_TEXT, HOUR_MARK_STEP,
            HOUR_TEXT_DISTANCE,
        )

        draw_subdials(
            painter, center, color, SUBAREA_DISTANCE, SUBDIAL_ANGLES,
            SUBDIAL_MARK_ANGLES, SUBDIAL_MARK_DISTANCE,
            SUBDIAL_MARK_LENGTH, SUBDIAL_MARK_THICKNESS,
        )

        draw_date_box(
            painter, center, color, NORTH_SUBAREA_ANGLE,
            SUBAREA_DISTANCE, DATE_BOX_WIDTH, DATE_BOX_HEIGHT,
            DATE_BOX_TOP_OFFSET, DATE_BOX_THICKNESS,
        )
    finally:
        painter.end()

    image = image.scaled(
        IMAGE_WIDTH, IMAGE_HEIGHT,
        _IGNORE_ASPECT_RATIO, _SMOOTH_TRANSFORMATION,
    )
    image = _snap_to_palette(image, color, BACKGROUND_COLOR)
    draw_hour_labels(
        image, center, color, HOUR_TEXT, HOUR_MARK_STEP, HOUR_TEXT_DISTANCE
    )
    draw_subdial_icons(
        image, center, color, SUBAREA_DISTANCE, SUBDIAL_ICONS,
        SUBDIAL_ICON_DISTANCE,
    )
    draw_into_active_layer(image)


# Krita's Scripter calls main() when it runs this file from disk.
