#!/usr/bin/env python3
"""Inline the WebAssembly module into the game page: index.html + saige_web.wasm -> one self-contained HTML file.

The output is page content without its own <html>/<head>/<body> skeleton (the form the claude.ai artifact host wraps); pass --standalone to wrap it in a
complete document for opening from disk or any static host."""
import base64
import sys
from pathlib import Path


def main(argv: list[str]) -> int:
    standalone = "--standalone" in argv
    args = [a for a in argv if a != "--standalone"]
    if len(args) != 3:
        print("usage: bundle.py [--standalone] index.html saige_web.wasm out.html", file=sys.stderr)
        return 2
    page = Path(args[0]).read_text(encoding="utf-8")
    marker = "__SAIGE_WASM_BASE64__"
    if page.count(marker) != 1:
        print(f"bundle.py: expected exactly one {marker} in {args[0]}", file=sys.stderr)
        return 1
    page = page.replace(marker, base64.b64encode(Path(args[1]).read_bytes()).decode("ascii"))
    if standalone:
        page = ('<!doctype html>\n<html lang="en">\n<head>\n<meta charset="utf-8">\n'
                '<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">\n'
                "<style>html,body{margin:0}</style>\n</head>\n<body>\n" + page + "\n</body>\n</html>\n")
    Path(args[2]).write_text(page, encoding="utf-8")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
