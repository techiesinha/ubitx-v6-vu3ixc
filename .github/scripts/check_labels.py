import os, json, sys

labels = [l.lower() for l in json.loads(os.environ['LABELS_JSON'])]
blocking = {'do not merge', 'abandoned'}
found = sorted(blocking & set(labels))
if found:
    print(f"::error::PR is blocked — remove label(s): {', '.join(found)}")
    sys.exit(1)
print("OK: no blocking labels.")
