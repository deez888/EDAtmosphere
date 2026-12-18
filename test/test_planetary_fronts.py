import math
import tempfile
import unittest
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from preview_fronts import front, smooth, write_png

class FrontTests(unittest.TestCase):
    def test_bounds(self):
        for r in (0.3,1,4,12,100):
            for i in range(-90,91,3):
                for j in range(-180,181,5):
                    f=front(math.radians(i),math.radians(j),r)
                    self.assertTrue(0 <= f <= 1)
    def test_seam(self):
        for lat in (-0.6,-0.2,0,0.2,0.6):
            self.assertAlmostEqual(front(lat,-math.pi,5),front(lat,math.pi,5),places=12)
    def test_poles_and_equator(self):
        for lon in range(10):
            self.assertEqual(front(math.pi/2,lon,5),0)
            self.assertEqual(front(0,lon,5),0)
    def test_northern_southern_symmetry(self):
        for lat in (0.1,0.3,0.5,0.7):
            self.assertAlmostEqual(front(lat,1,5),front(-lat,1,5))
    def test_smooth_limits(self):
        self.assertEqual(smooth(0,1,-1),0)
        self.assertEqual(smooth(0,1,2),1)
    def test_png(self):
        with tempfile.TemporaryDirectory() as t:
            out=Path(t)/'map.png'
            write_png(out,16,8,5,0)
            self.assertEqual(out.read_bytes()[:8],bytes.fromhex('89504e470d0a1a0a'))

if __name__ == '__main__':
    unittest.main()
