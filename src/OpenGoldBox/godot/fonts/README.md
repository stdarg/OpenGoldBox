# Interface symbols

The game bundles 18 characters from DejaVu Sans Bold 2.37. The narrow
no-break space is U+202F. The up and down triangles (U+25B2 and U+25BC)
are the attribute controls.
The up-down arrow (U+2195) marks a column that can be sorted, and the triple bar (U+2261)
is in the asset packs screen. Godot uses this font as a fallback at both
normal and compact window sizes. The game packages include
[the license](LICENSE.DejaVu.txt) in THIRD-PARTY-NOTICES.txt.

## Reproduce ui_symbols.ttf

Use the DejaVuSans-Bold.ttf from Debian's
[fonts-dejavu-core 2.37-9](https://deb.debian.org/debian/pool/main/f/fonts-dejavu/fonts-dejavu-core_2.37-9_all.deb)
under `usr/share/fonts/truetype/dejavu/`. Other builds of 2.37 can give
different results. The input SHA-256 is
`e2ea0660bb4a28bc19d5e8f5e9280e789753bd3c23065e5742d920bae7398dc4`.

Run this Python code in a scratch directory with that input and
`fonttools==4.61.1`. The two timestamps in the TrueType header preserve
the original subset's creation and modification dates for a byte comparison.

```python
from fontTools import subset

options = subset.Options()
options.parse_opts(["--name-IDs=*", "--notdef-outline", "--recalc-bounds", "--canonical-order"])
font = subset.load_font("DejaVuSans-Bold.ttf", options)
symbols = subset.Subsetter(options=options)
symbols.populate(text="\u202f←↑→↓↕↖↗↘↙≡▲▶▼◀◆○★")
symbols.subset(font)
font["head"].created = 0xE5531DB8
font["head"].modified = 0xE7489738
subset.save_font(font, "ui_symbols.ttf", options)
```

The output is 15,644 bytes. Its SHA-256 is
`eb67dda81ca4b77837a642e19a0e4b6eb069bc8734a61edaeb462b8b93c3ee6f`.
