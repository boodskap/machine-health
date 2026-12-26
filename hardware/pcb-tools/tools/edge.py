"""Says whether a picture with a clear background is cut off: exit code 1 when something in it touches the edge."""
import sys
from PIL import Image
a = Image.open(sys.argv[1]).getchannel("A").point(lambda v: 255 if v > 8 else 0); w, h = a.size; box = a.getbbox()
sys.exit(1 if box and (box[0] < 2 or box[1] < 2 or box[2] > w - 2 or box[3] > h - 2) else 0)
