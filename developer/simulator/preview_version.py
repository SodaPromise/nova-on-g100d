"""Read the same release fields used by the camera menu."""
from pathlib import Path

_fields = dict(line.split()[1:3] for line in
               Path(__file__).with_suffix(".h").read_text(encoding="ascii").splitlines()
               if line.startswith(("#define NOVA_MAJOR ", "#define NOVA_MINOR ", "#define NOVA_PATCH ", "#define NOVA_CHANNEL ")))
VERSION = "v{}.{}{} {}".format(_fields["NOVA_MAJOR"], _fields["NOVA_MINOR"], _fields["NOVA_PATCH"],
                             _fields["NOVA_CHANNEL"].strip('"'))
