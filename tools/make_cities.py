# Makes assets/cities.bin, the list of cities a followed flight can be over.
# Run by hand, with a folder holding cities5000.txt, admin1CodesASCII.txt and
# countryInfo.txt from https://download.geonames.org/export/dump/ (GeoNames,
# CC BY 4.0):  python tools/make_cities.py <folder>
#
# Each record: latitude and longitude x100 (int16, little-endian), the length
# of the name, the name in ASCII: "Boulder, Colorado", "Paris, France".
import math
import os
import struct
import sys

KM = 15  # a place this close to a bigger one is left out: Laval counts as Montreal
MAX_NAME = 21  # characters across the display

CA = {"Alberta": "AB", "British Columbia": "BC", "Manitoba": "MB", "New Brunswick": "NB",
      "Newfoundland and Labrador": "NL", "Nova Scotia": "NS", "Ontario": "ON", "Prince Edward Island": "PE",
      "Quebec": "QC", "Saskatchewan": "SK", "Yukon": "YT", "Northwest Territories": "NT", "Nunavut": "NU"}


def table(name, key, value):
    with open(os.path.join(sys.argv[1], name), encoding="utf-8") as f:
        return {c[key]: c[value] for c in (x.rstrip("\n").split("\t") for x in f if x[0] != "#")}


regions = table("admin1CodesASCII.txt", 0, 2)
countries = table("countryInfo.txt", 0, 4)


def label(city, country, admin1):
    """The longest form that fits: Boulder, Colorado / San Francisco, CA / San Francisco."""
    if country in ("US", "CA"):
        region = regions.get(country + "." + admin1, "")
        tries = [region, CA.get(region, "") if country == "CA" else admin1]
    else:
        tries = [{"GB": "UK", "AE": "UAE"}.get(country) or countries.get(country, "")]
    for t in tries:
        if t and t != city and len(city) + 2 + len(t) <= MAX_NAME:
            return city + ", " + t
    return city[:MAX_NAME].strip()


rows = []
with open(os.path.join(sys.argv[1], "cities5000.txt"), encoding="utf-8") as f:
    for line in f:
        c = line.rstrip("\n").split("\t")
        if c[7] in ("PPLX", "PPLH", "PPLQ", "PPLW"):  # city districts, abandoned places
            continue
        name = c[2].encode("ascii", "ignore").decode().split(",")[0].strip()
        if name:
            rows.append((int(c[14]), float(c[4]), float(c[5]), label(name, c[8], c[10])))
rows.sort(reverse=True)

grid, kept = {}, []
for pop, lat, lon, name in rows:
    scale = max(0.05, math.cos(math.radians(lat)))
    gy, gx = int(lat // 0.25), int(lon // 0.25)
    reach = int(KM / (27.8 * scale)) + 1
    if any(math.hypot((lat - a) * 111.2, (lon - b) * 111.2 * scale) < KM
           for y in (gy - 1, gy, gy + 1) for x in range(gx - reach, gx + reach + 1)
           for a, b in grid.get((y, x), ())):
        continue
    grid.setdefault((gy, gx), []).append((lat, lon))
    kept.append((lat, lon, name))

out = b"".join(struct.pack("<hhB", round(a * 100), round(b * 100), len(n)) + n.encode() for a, b, n in kept)
path = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "assets", "cities.bin")
with open(path, "wb") as f:
    f.write(out)
print(len(kept), "cities,", len(out), "bytes")
