"""Build the portable atlas seed. Runtime never contacts OIL."""
import argparse
import hashlib
import unicodedata
from datetime import date
from decimal import Decimal
import json
from pathlib import Path

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument("--oil", type=Path, help="Local OIL site regions snapshot")
parser.add_argument("--local-seed", type=Path, help="Write the enriched seed only to a local distribution")
args = parser.parse_args()
source = root / "Data/oil_summary.json"
if args.oil:
    snapshot = json.loads(args.oil.read_text(encoding="utf-8-sig"), parse_float=Decimal)
    regions = snapshot["regions"]
    names = sorted(unicodedata.normalize("NFC", r["name"].strip()).lower() for r in regions)
    if not names or not names[0] or len(names) != snapshot["count"] or len(set(names)) != len(names):
        raise ValueError("Region count or identity mismatch")
    start, end = map(date.fromisoformat, snapshot["period"].split(".."))
    if end < start:
        raise ValueError("Period is reversed")
    summary = {"source": args.oil.name, "period": snapshot["period"], "regions": len(names)}
    if args.local_seed:
        if snapshot.get("unit", "t") not in ("t", "т"):
            raise ValueError("Expected tonnes")
        amounts = [r["amount"] for r in regions]
        if any(type(x) not in (int, Decimal) or x < 0 or x*10 != int(x*10) for x in amounts):
            raise ValueError("Expected complete amounts in tenths of a tonne")
        identity = json.dumps(names,ensure_ascii=False,separators=(",",":")).encode()
        summary.update(days=(end-start).days+1, measured=len(names), tonnes=float(sum(amounts)),
                       coverage=hashlib.sha256(identity).hexdigest())
    else:
        source.write_text(json.dumps(summary, ensure_ascii=False, indent=2), encoding="utf-8")
else:
    summary = json.loads(source.read_text(encoding="utf-8"))
catalog = json.loads((root / "Data/catalog.json").read_text(encoding="utf-8-sig"))
catalog["oil"] = summary
target = args.local_seed or root / "Content/ImpulsAI/Atlas/seed.js"
target.write_text("const seed = " + json.dumps(catalog, ensure_ascii=False, indent=2) + ";\n", encoding="utf-8")
