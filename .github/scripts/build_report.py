import json, os, sys

with open(sys.argv[1]) as f:
    r = json.load(f)

boards = r.get('boards', []) if isinstance(r, dict) else []
if not boards:
    print("ERROR: 'boards' key missing or empty in report JSON", file=sys.stderr)
    sys.exit(1)

sketches = boards[0].get('sketches', [])
if not sketches:
    print("ERROR: 'sketches' key missing or empty in boards[0]", file=sys.stderr)
    sys.exit(1)

sizes = sketches[0].get('sizes', [])
if not sizes:
    print("ERROR: 'sizes' key missing or empty in sketches[0]", file=sys.stderr)
    sys.exit(1)

def get_size(name):
    s = next((x for x in sizes if x['name'] == name), None)
    if s is None:
        available = [x['name'] for x in sizes]
        print(f"ERROR: '{name}' not found in sizes. Available: {available}", file=sys.stderr)
        sys.exit(1)
    current = s.get('current', {})
    used = current.get('absolute')
    if used is None:
        print(f"ERROR: 'current.absolute' missing for {name}", file=sys.stderr)
        sys.exit(1)
    pct = round(current.get('relative', 0), 1)
    maxi = s.get('maximum')
    if maxi is None:
        print(f"ERROR: 'maximum' missing for {name}", file=sys.stderr)
        sys.exit(1)
    return used, maxi - used, maxi, pct

flash_used, flash_free, flash_max, flash_pct = get_size('flash')
ram_used,   ram_free,   ram_max,   ram_pct   = get_size('RAM for global variables')

with open(os.environ['GITHUB_STEP_SUMMARY'], 'a') as f:
    f.write(f"""## Build Size Report

| | Used | Free | Maximum | % Used |
|---|---|---|---|---|
| **Flash** | {flash_used} bytes | {flash_free} bytes | {flash_max} bytes | {flash_pct}% |
| **RAM** | {ram_used} bytes | {ram_free} bytes | {ram_max} bytes | {ram_pct}% |
""")
