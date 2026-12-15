# Turns web/app.html into src/webapp.h so the firmware can serve it.
#
# PlatformIO runs this before every build (see extra_scripts in
# platformio.ini), so just edit web/app.html and build. You can also run it
# by hand: python tools/embed_webapp.py
import os

try:
    Import("env")  # noqa: F821  (only defined inside PlatformIO)
    ROOT = env["PROJECT_DIR"]  # noqa: F821
except NameError:
    ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

SRC = os.path.join(ROOT, "web", "app.html")
DST = os.path.join(ROOT, "src", "webapp.h")
DELIM = "WEBAPP"

with open(SRC, encoding="utf-8") as f:
    html = f.read()
if ")" + DELIM + '"' in html:
    raise SystemExit("app.html contains the raw-string delimiter )" + DELIM + '"')

header = (
    "// Generated from web/app.html by tools/embed_webapp.py. Don't edit here:\n"
    "// edit web/app.html and build (PlatformIO regenerates this file).\n"
    "#pragma once\n#include <Arduino.h>\n\n"
    'static const char WEBAPP_HTML[] PROGMEM = R"' + DELIM + "(" + html + ")" + DELIM + '";\n'
)

old = None
if os.path.exists(DST):
    with open(DST, encoding="utf-8") as f:
        old = f.read()
if old != header:
    with open(DST, "w", encoding="utf-8", newline="\n") as f:
        f.write(header)
    print("embed_webapp: wrote src/webapp.h (%d bytes of HTML)" % len(html.encode("utf-8")))
