import json, os, sys

with open(sys.argv[1]) as f:
    r = json.load(f)

if isinstance(r, list):
    if not r:
        print("ERROR: report JSON is an empty list", file=sys.stderr)
        sys.exit(1)
    sketch = r[0]
else:
    sketch = r

if 'compilations' in sketch:
    compilations = sketch['compilations']
    if not compilations:
        print("ERROR: compilations array is empty in report JSON", file=sys.stderr)
        sys.exit(1)
    if 'sizes' not in compilations[0]:
        print("ERROR: 'sizes' key missing from first compilation in report JSON", file=sys.stderr)
        sys.exit(1)
    sizes = compilations[0]['sizes']
elif 'sizes' in sketch:
    sizes = sketch['sizes']
else:
    print("ERROR: report JSON has neither 'compilations' nor 'sizes' key", file=sys.stderr)
    print(f"DEBUG top-level type: {type(r).__name__}", file=sys.stderr)
    print(f"DEBUG sketch keys: {list(sketch.keys()) if isinstance(sketch, dict) else repr(sketch)}", file=sys.stderr)
    print(f"DEBUG full JSON:\n{json.dumps(r, indent=2)[:2000]}", file=sys.stderr)
    sys.exit(1)

def get_size(name):
    s = next((x for x in sizes if x['name'] == name), None)
    if s is None:
        print(f"ERROR: '{name}' not found in sizes array", file=sys.stderr)
        sys.exit(1)
    if 'current' not in s:
        print(f"ERROR: 'current' missing for {name} in report JSON", file=sys.stderr)
        sys.exit(1)
    used = s['current'].get('absolute', s['current'].get('bytes'))
    if used is None:
        print(f"ERROR: no 'absolute' or 'bytes' key in current for {name}", file=sys.stderr)
        sys.exit(1)
    pct_raw = s['current'].get('relative', s['current'].get('percentage'))
    if pct_raw is None:
        print(f"ERROR: no 'relative' or 'percentage' key in current for {name}", file=sys.stderr)
        sys.exit(1)
    pct = round(pct_raw, 1)
    maxi = s.get('maximum')
    if maxi is None:
        print(f"ERROR: 'maximum' missing for {name} in report JSON", file=sys.stderr)
        sys.exit(1)
    free = maxi - used
    return used, free, maxi, pct

flash_used, flash_free, flash_max, flash_pct = get_size('Flash')
ram_used,   ram_free,   ram_max,   ram_pct   = get_size('RAM')

with open(os.environ['GITHUB_STEP_SUMMARY'], 'a') as f:
    f.write(f"""## Build Size Report

| | Used | Free | Maximum | % Used |
|---|---|---|---|---|
| **Flash** | {flash_used} bytes | {flash_free} bytes | {flash_max} bytes | {flash_pct}% |
| **RAM** | {ram_used} bytes | {ram_free} bytes | {ram_max} bytes | {ram_pct}% |
""")
