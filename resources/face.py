"""Draw the watchface into the active paint layer of the active Krita document.

In Krita, open this file with Tools > Scripts > Scripter and press Run.
The active document must be 260x260 with RGBA/U8 pixels, and the selected
layer must be an unlocked paint layer at the document origin. Its contents
are replaced with the rendered watchface.
"""

import math

try:
    from PyQt6.QtCore import QByteArray, QPointF, QRectF, Qt
    from PyQt6.QtGui import QColor, QFont, QImage, QPainter, QPainterPath, QPen

    _IMAGE_FORMAT = QImage.Format.Format_ARGB32
    _ANTIALIASING = QPainter.RenderHint.Antialiasing
    _TEXT_ANTIALIASING = QPainter.RenderHint.TextAntialiasing
    _IGNORE_ASPECT_RATIO = Qt.AspectRatioMode.IgnoreAspectRatio
    _SMOOTH_TRANSFORMATION = Qt.TransformationMode.SmoothTransformation
    _FLAT_CAP = Qt.PenCapStyle.FlatCap
    _MITER_JOIN = Qt.PenJoinStyle.MiterJoin
    _NO_BRUSH = Qt.BrushStyle.NoBrush
except ImportError:  # Krita 5 (PyQt5)
    from PyQt5.QtCore import QByteArray, QPointF, QRectF, Qt
    from PyQt5.QtGui import QColor, QFont, QImage, QPainter, QPainterPath, QPen

    _IMAGE_FORMAT = QImage.Format_ARGB32
    _ANTIALIASING = QPainter.Antialiasing
    _TEXT_ANTIALIASING = QPainter.TextAntialiasing
    _IGNORE_ASPECT_RATIO = Qt.IgnoreAspectRatio
    _SMOOTH_TRANSFORMATION = Qt.SmoothTransformation
    _FLAT_CAP = Qt.FlatCap
    _MITER_JOIN = Qt.MiterJoin
    _NO_BRUSH = Qt.NoBrush

from krita import Krita


# ---------------------------------------------------------------------------
# Settings
# ---------------------------------------------------------------------------

# Canvas
IMAGE_WIDTH = 260
IMAGE_HEIGHT = 260
RENDER_SCALE = 8  # supersampling factor for antialiasing
BACKGROUND_COLOR = "#000000"
COLOR = "#AAAAFF"

# Hour markings: 12 ticks on the outer ring, 30 degrees apart. They overlap
# and replace the minute markings at each hour, and end at the image edge.
HOUR_MARK_DISTANCE = 120
HOUR_MARK_LENGTH = 10
HOUR_MARK_THICKNESS = 3

# Hour marking text: distance is to the centre of each label.
# Even hours use Roman numerals; odd hours use a short radial line.
HOUR_TEXT_DISTANCE = 100
HOUR_TEXT_FONT = "DejaVu Sans"
HOUR_TEXT_SIZE = 24  # pixels
HOUR_TEXT_WEIGHT = 600  # 1-1000, like CSS font-weight
HOUR_TEXT = [
    "XII", "|", "II", "|", "IV", "|", "VI", "|", "VIII", "|", "X", "|",
]

# Minute markings: start at the outer ring and also end at the image edge.
MINUTE_MARK_DISTANCE = 125
MINUTE_MARK_LENGTH = 5
MINUTE_MARK_THICKNESS = 1

# Four subareas (north: date box, east/south/west: dials).
# This is the distance from the canvas centre to each subarea's centre.
# Keep in sync with src/c/dials.c (north/east/south/west dial centers).
SUBAREA_DISTANCE = 50

# Eleven-mark subdials with a bottom gap for the subdial icon.
SUBDIAL_MARK_DISTANCE = 18
SUBDIAL_MARK_LENGTH = 6
SUBDIAL_MARK_THICKNESS = 2
SUBDIAL_ICON_DISTANCE = 20

# North date box outline (no text is drawn inside it). Keep its width and
# horizontal placement aligned with src/c/dials.c, but do not copy the date
# text box's y coordinate or height from that file.
DATE_BOX_WIDTH = 40
DATE_BOX_HEIGHT = 15
DATE_BOX_TOP_OFFSET = 0
DATE_BOX_THICKNESS = 1


# ---------------------------------------------------------------------------
# Drawing
# ---------------------------------------------------------------------------

# Add a mark at 12 o'clock and omit 6 o'clock, leaving one 60-degree gap
# at the bottom.
_SUBDIAL_MARK_ANGLES = (0.0, 30.0, 60.0, 90.0, 120.0, 150.0,
                        210.0, 240.0, 270.0, 300.0, 330.0)

# The south dial keeps only the five markings across its top arc.
_SOUTH_SUBDIAL_MARK_ANGLES = (300.0, 330.0, 0.0, 30.0, 60.0)


def _validate_settings():
    if len(HOUR_TEXT) != 12 or not all(isinstance(label, str) for label in HOUR_TEXT):
        raise ValueError("HOUR_TEXT must be a list of 12 strings")
    if IMAGE_WIDTH <= 0 or IMAGE_HEIGHT <= 0:
        raise ValueError("IMAGE_WIDTH and IMAGE_HEIGHT must be positive")
    if int(RENDER_SCALE) != RENDER_SCALE or RENDER_SCALE < 1:
        raise ValueError("RENDER_SCALE must be a positive integer")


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


def _draw_battery_icon(painter, center, color):
    painter.save()
    painter.translate(center)
    painter.scale(0.85, 0.85)
    pen = QPen(color)
    pen.setWidthF(1.5)
    pen.setJoinStyle(_MITER_JOIN)
    painter.setPen(pen)
    painter.setBrush(_NO_BRUSH)
    painter.drawRoundedRect(QRectF(-7.0, -4.0, 12.0, 8.0), 1.5, 1.5)
    painter.fillRect(QRectF(-5.5, -2.0, 4.0, 4.0), color)
    painter.fillRect(QRectF(5.0, -2.0, 2.0, 4.0), color)
    painter.restore()


def _draw_message_icon(painter, center, color):
    painter.save()
    painter.translate(center.x(), center.y() - 1.5)
    painter.scale(0.85, 0.85)
    path = QPainterPath()
    path.moveTo(-5.0, -5.0)
    path.lineTo(5.0, -5.0)
    path.quadTo(7.0, -5.0, 7.0, -3.0)
    path.lineTo(7.0, 2.0)
    path.quadTo(7.0, 4.0, 5.0, 4.0)
    path.lineTo(1.0, 4.0)
    path.lineTo(-2.0, 8.0)
    path.lineTo(-2.0, 4.0)
    path.lineTo(-5.0, 4.0)
    path.quadTo(-7.0, 4.0, -7.0, 2.0)
    path.lineTo(-7.0, -3.0)
    path.quadTo(-7.0, -5.0, -5.0, -5.0)
    path.closeSubpath()
    pen = QPen(color)
    pen.setWidthF(1.5)
    pen.setJoinStyle(_MITER_JOIN)
    painter.setPen(pen)
    painter.setBrush(_NO_BRUSH)
    painter.drawPath(path)
    painter.restore()


def _draw_footsteps_icon(painter, center, color):
    def draw_foot(offset_x, offset_y, angle):
        painter.save()
        painter.translate(center.x() + offset_x, center.y() + offset_y)
        painter.rotate(angle)
        sole = QPainterPath()
        sole.addEllipse(QRectF(-1.9, -2.0, 3.8, 7.0))
        toe = QPainterPath()
        toe.addEllipse(QRectF(-1.6, -5.6, 3.2, 3.6))
        painter.fillPath(sole, color)
        painter.fillPath(toe, color)
        painter.restore()

    draw_foot(-2.8, 1.3, -12.0)
    draw_foot(2.8, -1.3, 12.0)


def _set_font_weight(font, weight):
    if hasattr(QFont, "Weight"):
        # Qt 6 uses 100-1000. Snap to a named weight Qt accepts.
        supported = (100, 200, 300, 400, 500, 600, 700, 800, 900)
        nearest = min(supported, key=lambda value: abs(value - float(weight)))
        font.setWeight(QFont.Weight(nearest))
    else:
        # PyQt5 uses the older 0-99 weight scale.
        font.setWeight(max(0, min(99, int(round(float(weight) / 10.0)))))


def _draw_centered_text(painter, center, text, font, color, angle_degrees=0.0):
    path = QPainterPath()
    path.addText(0.0, 0.0, font, text)
    bounds = path.boundingRect()

    painter.save()
    painter.translate(center.x(), center.y())
    painter.rotate(angle_degrees)
    painter.translate(-bounds.center().x(), -bounds.center().y())
    painter.fillPath(path, color)
    painter.restore()


def _snap_to_palette(image, color):
    """Keep only background and foreground colors after supersampling."""
    result = QImage(image.size(), _IMAGE_FORMAT)
    result.fill(QColor(BACKGROUND_COLOR))
    threshold = (color.red() + color.green() + color.blue()) / 2.0
    for y in range(image.height()):
        for x in range(image.width()):
            pixel = QColor(image.pixel(x, y))
            if pixel.red() + pixel.green() + pixel.blue() > threshold:
                result.setPixel(x, y, color.rgb())
    return result


def render_watchface():
    """Render the watchface into an opaque QImage and return it."""
    _validate_settings()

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

        # Minute markings: 60 ticks, 6 degrees apart.
        for index in range(60):
            _draw_mark(
                painter, center, index * 6.0,
                MINUTE_MARK_DISTANCE, MINUTE_MARK_LENGTH,
                MINUTE_MARK_THICKNESS, color,
            )

        # Hour markings: 12 ticks, 30 degrees apart, replacing the minute
        # markings at each hour. Their length is 2x the minute markings.
        for index in range(12):
            _draw_mark(
                painter, center, index * 30.0,
                HOUR_MARK_DISTANCE, HOUR_MARK_LENGTH,
                HOUR_MARK_THICKNESS, color,
            )

        # Hour labels: Roman numerals on even hours, vertical bars on odd
        # hours, all rotated with their markings.
        font = QFont(HOUR_TEXT_FONT)
        font.setPixelSize(int(HOUR_TEXT_SIZE))
        _set_font_weight(font, HOUR_TEXT_WEIGHT)
        for index, label in enumerate(HOUR_TEXT):
            angle = index * 30.0
            label_center = _polar_point(center, HOUR_TEXT_DISTANCE, angle)
            _draw_centered_text(
                painter, label_center, label, font, color, angle
            )

        # Dials directly east, south and west of the centre, with an icon in
        # each bottom gap: battery, notification, and footsteps.
        subdials = (
            (90.0, _SUBDIAL_MARK_ANGLES, _draw_battery_icon),
            (180.0, _SOUTH_SUBDIAL_MARK_ANGLES, _draw_message_icon),
            (270.0, _SUBDIAL_MARK_ANGLES, _draw_footsteps_icon),
        )
        for subarea_angle, mark_angles, draw_icon in subdials:
            dial_center = _polar_point(center, SUBAREA_DISTANCE, subarea_angle)
            for mark_angle in mark_angles:
                _draw_mark(
                    painter, dial_center, mark_angle,
                    SUBDIAL_MARK_DISTANCE, SUBDIAL_MARK_LENGTH,
                    SUBDIAL_MARK_THICKNESS, color,
                )
            icon_center = QPointF(
                dial_center.x(), dial_center.y() + SUBDIAL_ICON_DISTANCE
            )
            draw_icon(painter, icon_center, color)

        # Outline box for the date in the northern subarea.
        north_center = _polar_point(center, SUBAREA_DISTANCE, 0.0)
        date_box = QRectF(
            north_center.x() - DATE_BOX_WIDTH / 2.0,
            north_center.y() + DATE_BOX_TOP_OFFSET,
            DATE_BOX_WIDTH,
            DATE_BOX_HEIGHT,
        )
        pen = QPen(color)
        pen.setWidthF(DATE_BOX_THICKNESS)
        pen.setJoinStyle(_MITER_JOIN)
        painter.setPen(pen)
        painter.setBrush(_NO_BRUSH)
        # Align the 1 px stroke to the pixel grid while keeping the same
        # outer 42x15 footprint and black interior.
        painter.drawRect(date_box.adjusted(0.5, 0.5, -0.5, -0.5))
    finally:
        painter.end()

    image = image.scaled(
        IMAGE_WIDTH, IMAGE_HEIGHT,
        _IGNORE_ASPECT_RATIO, _SMOOTH_TRANSFORMATION,
    )
    return _snap_to_palette(image, color)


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


def main():
    image = render_watchface()
    draw_into_active_layer(image)


# Krita's Scripter calls main() when it runs this file from disk.
