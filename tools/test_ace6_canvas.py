"""Host-only regression tests for the PLQ110 display experiment."""
from fractions import Fraction
import unittest

from ace6_canvas import MODES, PANEL, mapping


class CanvasTests(unittest.TestCase):
    def test_native_keeps_pixel_centres(self):
        native = mapping("native")
        self.assertEqual(native.canvas, PANEL)
        self.assertEqual(native.touch(1271, 2799), (1271.5, 2799.5))

    def test_fit_does_not_clamp_bars_to_edge_controls(self):
        fit = mapping("fit")
        self.assertEqual(fit.offset, (0, Fraction(1156, 67)))
        for y in (0, 16, 2783, 2799):
            self.assertIsNone(fit.touch(636, y))
        for y in (17, 2782):
            self.assertIsNotNone(fit.touch(636, y))

    def test_fill_crops_equal_widths(self):
        fill = mapping("fill")
        left, top = fill.offset
        self.assertEqual(top, 0)
        self.assertEqual(left, Fraction(-3468, 437))
        first = fill.touch(0, 0)[0]
        self.assertGreater(first, 7)
        self.assertEqual(first + fill.touch(1271, 0)[0], 1206)

    def test_stretch_fills_panel_and_changes_aspect(self):
        stretch = mapping("stretch")
        self.assertEqual(stretch.offset, (0, 0))
        self.assertEqual(stretch.to_panel(1206, 2622), PANEL)
        self.assertGreater(stretch.sy, stretch.sx)

    def test_landscape_transposes_oriented_coordinates(self):
        for mode in MODES:
            portrait, landscape = mapping(mode), mapping(mode, True)
            self.assertEqual(landscape.offset, portrait.offset[::-1])
            self.assertEqual(landscape.touch(23, 77), portrait.touch(77, 23)[::-1])
        self.assertIsNone(mapping("fit", True).touch(16, 636))

    def test_round_trip_visible_pixels(self):
        for mode in MODES:
            view = mapping(mode)
            for x in (0, 635, 636, 1271):
                for y in (17, 1399, 1400, 2782):
                    self.assertEqual(view.to_panel(*view.touch(x, y)), (x + .5, y + .5))

    def test_invalid_pixels(self):
        for point in ((-1, 0), (0, -1), (1272, 0), (0, 2800)):
            with self.assertRaises(ValueError):
                mapping("fill").touch(*point)


if __name__ == "__main__":
    unittest.main()
