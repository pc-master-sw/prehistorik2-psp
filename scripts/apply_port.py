"""Generate the adapted sources in the local build directory."""

import json
import sys
from pathlib import Path

engine, build = map(Path, sys.argv[1:])
edits = json.loads(Path(__file__).with_name("port-edits.json").read_text(encoding="utf-8"))

for source, changes in edits.items():
    lines = (engine / source).read_text(encoding="utf-8").splitlines()
    # All line numbers refer to the pinned upstream revision. Start at the end
    # so inserting or deleting lines never shifts the remaining edits.
    for change in reversed(changes):
        start = change["line"] - 1
        lines[start:start + change["remove"]] = change["insert"]
    (build / Path(source).name).write_text("\n".join(lines) + "\n", encoding="utf-8")
