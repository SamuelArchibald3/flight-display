# Makes canada.txt, the real type of every airliner on the Canadian register.
# Registrations are reused, and the free aircraft databases can take months to
# notice: they had Air Canada's A220 C-FHPH as a 1940s seaplane.
# .github/workflows/registry.yml runs this every day:
#   python tools/make_registry.py <ccarcsdb.zip> <canada.txt>
# The zip is from https://wwwapps.tc.gc.ca/Saf-Sec-Sur/2/CCARCS-RIACC/DDZip.aspx
#
# Each line is 12 bytes, sorted, so the display can search it as it is: the code
# the plane broadcasts, a space, the ICAO type padded to 4, a newline.
import csv
import io
import re
import sys
import zipfile

# Columns of carscurr.txt, listed in carslayout.txt.
MODEL, KG, MODE_S = 4, 19, 42

# The register's model name -> ICAO type. The first match counts.
TYPES = [(re.compile(p), t) for p, t in [
    (r"^BD-500-1A10", "BCS1"), (r"^BD-500-1A11", "BCS3"),
    (r"^A319-1", "A319"), (r"^A320-2[1-3]", "A320"), (r"^A320-2[57]", "A20N"),
    (r"^A321-[12][1-3]", "A321"), (r"^A321-2[57]", "A21N"),
    (r"^A330-2", "A332"), (r"^A330-3", "A333"), (r"^A330-9", "A339"),
    # "737-8" alone is the MAX; the older ones have more after it: 737-8CT, 737-800.
    (r"^737-7$", "B37M"), (r"^737-8(200)?$", "B38M"), (r"^737-9$", "B39M"), (r"^737-10$", "B3XM"),
    (r"^737-2", "B732"), (r"^737-3", "B733"), (r"^737-4", "B734"), (r"^737-5", "B735"),
    (r"^737-6", "B736"), (r"^737-7", "B737"), (r"^737-8", "B738"), (r"^737-9", "B739"),
    (r"^757-2", "B752"), (r"^767-2", "B762"), (r"^767-3", "B763"),
    (r"^777-(2..LR|F)", "B77L"), (r"^777-2", "B772"), (r"^777-3..ER", "B77W"),
    (r"^787-8", "B788"), (r"^787-9", "B789"), (r"^787-10", "B78X"),
    (r"^ERJ 170-100", "E170"), (r"^ERJ 170-200", "E75S"), (r"^ERJ 190-100", "E190"), (r"^ERJ 190-200", "E195"),
    (r"^ERJ 190-300", "E290"), (r"^ERJ 190-400", "E295"),
    (r"^CL-600[- ]2B19 \(Series 1", "CRJ1"), (r"^CL-600[- ]2B19", "CRJ2"), (r"^CL-600[- ]2C1", "CRJ7"),
    (r"^CL-600[- ]2D", "CRJ9"),
    (r"^DHC-8-1", "DH8A"), (r"^DHC-8-2", "DH8B"), (r"^DHC-8-3", "DH8C"), (r"^DHC-8-4", "DH8D"), (r"^DHC-7", "DHC7"),
    (r"^ATR 42-[23]", "AT43"), (r"^ATR 42-5", "AT45"), (r"^ATR 72-", "AT72"),
    (r"^SAAB (SF)?340", "SF34"), (r"^1900", "B190"), (r"^SA227-(AC|CC|DC)", "SW4"), (r"^B300C?$", "B350"),
]]


def airliner_type(model):
    return next((t for p, t in TYPES if p.search(model)), None)


def convert(rows):
    """Lines for the display. rows: those of carscurr.txt."""
    found = {}
    for r in rows:
        # The weight keeps out small planes with a similar name.
        if len(r) <= MODE_S or not re.fullmatch("[01]{24}", r[MODE_S]) or float(r[KG] or 0) < 5000:
            continue
        t = airliner_type(r[MODEL].strip())
        if t:
            found["%06x" % int(r[MODE_S], 2)] = t
    return ["%s %-4s\n" % x for x in sorted(found.items())]


assert airliner_type("737-8") == "B38M" and airliner_type("737-8CT") == airliner_type("737-800") == "B738"
assert airliner_type("777-233LR") == "B77L" and airliner_type("CL-600-2B16 (Series 604)") is None

if __name__ == "__main__":
    with zipfile.ZipFile(sys.argv[1]) as z, z.open("carscurr.txt") as f:
        lines = convert(csv.reader(io.TextIOWrapper(f, "latin-1", newline="")))
    # Keep yesterday's list if the register comes back broken or changes its columns.
    if len(lines) < 1000:
        sys.exit("only %d airliners: not the register as we know it" % len(lines))
    with open(sys.argv[2], "w", newline="") as f:
        f.writelines(lines)
    print(len(lines), "airliners")
