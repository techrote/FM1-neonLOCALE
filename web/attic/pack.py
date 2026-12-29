# SPDX-License-Identifier: GPL-3.0-only
import base64
from pathlib import Path
root = Path(__file__).resolve().parents[2]
page = Path(__file__).with_name("index.html.in").read_text()
for token, path in [("__CURRENT__", "build/web/local.wasm"), ("__SOUNDS__", "tools/signe/ambience/signe_ambience.bin")]:
    page = page.replace(token, base64.b64encode((root/path).read_bytes()).decode("ascii"))
(root/"build/web/index.html").write_text(page)
