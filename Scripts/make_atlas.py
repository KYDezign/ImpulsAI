"""Build the portable atlas seed. Runtime never contacts OIL."""
import argparse
import json
from pathlib import Path

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument("--oil", type=Path, help="Local OIL site regions snapshot")
args = parser.parse_args()
source = root / "Data/oil_summary.json"
if args.oil:
    snapshot = json.loads(args.oil.read_text(encoding="utf-8-sig"))
    regions = snapshot["regions"]
    if len(regions) != snapshot["count"] or len({r["name"] for r in regions}) != len(regions):
        raise ValueError("Region count or identity mismatch")
    summary = {"source": args.oil.name, "period": snapshot["period"], "regions": len(regions)}
    source.write_text(json.dumps(summary, ensure_ascii=False, indent=2), encoding="utf-8")
catalog = json.loads((root / "Data/catalog.json").read_text(encoding="utf-8-sig"))
catalog["oil"] = json.loads(source.read_text(encoding="utf-8"))
(root / "Content/Atlas/seed.js").write_text("const seed = " + json.dumps(catalog, ensure_ascii=False, indent=2) + ";\n", encoding="utf-8")
