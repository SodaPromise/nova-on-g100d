"""Read the display version used by the camera menu."""
from pathlib import Path
import re

_header = Path(__file__).with_suffix(".h").read_text(encoding="ascii")
VERSION = re.search(r'^#define NOVA_VERSION "([^"]+)"$', _header, re.M)[1]
