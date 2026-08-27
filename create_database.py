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

#    if ac_types.get(t):
#        ac_types[t] += 1
#    else:
#        ac_types[t] = 1

 
    if db.get(decoded["icao"]):
        dupes += 1
        continue
    db[decoded["icao"]] = t

dbf.close()

# ac_types_l = list()
# for ac,n in ac_types.items():
#     ac_types_l.append((ac, n))
# ac_types_l.sort(key=lambda x: x[1], reverse=True)
# print("Common types:")
# for i, t in enumerate(ac_types_l):
#     if i + 1 > 30:
#         break
#     print(i + 1, t)

with open("aircraft_types.json", "w") as f:
    f.write(json.dumps(db))


def handle_number(n):
    s = str()
    if n <= 5000:
        s = str(n)
    elif n < 10**6:
        s = f"{round(n/1000, 1)} * 10^3"
    elif n < 10**9:
        s = f"{round(n/10**6, 1)} * 10^6"
    else:
        s = f"{round(n/10**9, 1)} * 10^9"

    return s

skipped = missing + invalid + useless + dupes
print(f"{handle_number(total)} processed in total, of which ...")
print(f"- {handle_number(total - skipped)} were added; and")
print(f"- {handle_number(skipped)} were skipped because ...")
print(f"| {handle_number(invalid)} where invalid")
print(f"| {handle_number(missing)} had missing data")
print(f"| {handle_number(useless)} had useless data")
print(f"| {handle_number(dupes)} where duplicates")

