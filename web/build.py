#!/usr/bin/env python3
"""Join head.html, dsp.js and ui.js into one self-contained index.html."""
from pathlib import Path
d = Path(__file__).resolve().parent
read = lambda n: (d / n).read_text(encoding="utf-8")
(d / "index.html").write_text(read("head.html") + read("dsp.js") + "</script><script>\n" + read("ui.js") + "</script></body></html>\n", encoding="utf-8")
print("wrote", d / "index.html")
