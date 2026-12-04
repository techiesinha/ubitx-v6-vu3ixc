import json, os, sys

with open(sys.argv[1]) as f:
    r = json.load(f)

boards = r.get('boards', []) if isinstance(r, dict) else []
if not boards:
    print("Could not find 'boards' in report — skipping badge update.")
    sys.exit(0)

sketches = boards[0].get('sketches', [])
sizes = sketches[0].get('sizes', []) if sketches else []

def get_size(name):
    s = next((x for x in sizes if x['name'] == name), None)
    if s is None:
        return None, None, None
    current = s.get('current', {})
    used = current.get('absolute')
    pct  = round(current.get('relative', 0), 1)
    maxi = s.get('maximum', 0)
    return used, maxi, pct

flash_used, flash_max, flash_pct = get_size('flash')
ram_used,   ram_max,   ram_pct   = get_size('RAM for global variables')

if flash_used is None or ram_used is None:
    print("Could not extract sizes — writing NA badges.")
    with open('/tmp/flash.json', 'w') as f:
        json.dump({"schemaVersion": 1, "label": "flash", "message": "N/A", "color": "lightgrey"}, f)
    with open('/tmp/ram.json', 'w') as f:
        json.dump({"schemaVersion": 1, "label": "RAM", "message": "N/A", "color": "lightgrey"}, f)
    sys.exit(0)

def flash_color(pct):
    if pct < 85: return 'green'
    if pct < 92: return 'yellow'
    if pct < 96: return 'orange'
    return 'red'

def ram_color(pct):
    if pct < 60: return 'green'
    if pct < 75: return 'yellow'
    if pct < 85: return 'orange'
    return 'red'

with open('/tmp/flash.json', 'w') as f:
    json.dump({"schemaVersion": 1, "label": "flash",
               "message": f"{flash_used}B / {flash_max}B ({flash_pct}%)",
               "color": flash_color(flash_pct)}, f)
with open('/tmp/ram.json', 'w') as f:
    json.dump({"schemaVersion": 1, "label": "RAM",
               "message": f"{ram_used}B / {ram_max}B ({ram_pct}%)",
               "color": ram_color(ram_pct)}, f)

print(f"Flash: {flash_used}B / {flash_max}B ({flash_pct}%)")
print(f"RAM:   {ram_used}B / {ram_max}B ({ram_pct}%)")
