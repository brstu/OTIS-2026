import sys
import xml.etree.ElementTree as ET

if len(sys.argv) < 2:
    print("[WARNING] No coverage XML path given")
    sys.exit(1)

try:
    tree = ET.parse(sys.argv[1])
    root = tree.getroot()
except Exception as exc:
    print(f"[WARNING] Failed to parse coverage XML: {exc}")
    sys.exit(1)

print("=======================================")
print(" Coverage summary (Cobertura XML)")
print("=======================================")

total_lines = 0
covered_lines = 0

for cls in root.findall('.//class'):
    filename = cls.get('filename', 'unknown')
    lines = cls.findall('./lines/line')
    if not lines:
        continue
    covered = sum(1 for l in lines if int(l.get('hits', '0')) > 0)
    total = len(lines)
    total_lines += total
    covered_lines += covered
    pct = 100.0 * covered / total if total else 0.0
    print(f"  {filename}: {pct:5.1f}% ({covered}/{total})")

if total_lines:
    total_pct = 100.0 * covered_lines / total_lines
    print("---------------------------------------")
    print(f"  TOTAL: {total_pct:5.1f}% ({covered_lines}/{total_lines})")
print("=======================================")