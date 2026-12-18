import json
import requests
import gzip

r = requests.get("https://downloads.adsbexchange.com/downloads/basic-ac-db.json.gz", stream=True)
dbf = gzip.open(r.raw)

db = dict()

total = 0
invalid = 0
missing = 0
useless = 0
dupes = 0

ac_types = dict()
for i, line in enumerate(dbf.readlines()):
    total += i
    try:
        decoded = json.loads(line)
    except:
        invalid += 1
        continue

    if not decoded.get("icao") or not decoded.get("icaotype") or not decoded.get("reg"):
        missing += 1
        continue

    t = decoded["icaotype"]
   
    if t in ["GLID", "ZZZZ", "BALL", "ULAC", "DRON", "GND"]:
        useless += 1
        continue
 
    if db.get(decoded["icao"]):
        dupes += 1
        continue
    db[decoded["icao"]] = t

dbf.close()

with open("aircraft_types.json", "w") as f:
    f.write(json.dumps(db))


def handle_number(n):
    s = str()
    if n <= 5000:
        s = f"\033[1m{n}\033[0m"
    elif n < 10**6:
        s = f"\033[1m{round(n/1000, 1)} thousand\033[0m"
    elif n < 10**9:
        s = f"\033[1m{round(n/10**6, 1)} million\033[0m"
    else:
        s = f"\033[1m{round(n/10**9, 1)} billion\033[0m"

    return s

skipped = missing + invalid + useless + dupes
print(f"{handle_number(total)} processed in total, of which ...")
print(f"- {handle_number(total - skipped)} were added; and")
print(f"- {handle_number(skipped)} were skipped because ...")
print(f"| {handle_number(invalid)} where invalid")
print(f"| {handle_number(missing)} had missing data")
print(f"| {handle_number(useless)} had useless data")
print(f"| {handle_number(dupes)} where duplicates")

