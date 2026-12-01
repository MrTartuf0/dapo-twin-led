# Build guide: figures and PDF

The text lives in [`docs/costruzione/build-guide.md`](../../docs/costruzione/build-guide.md), the Italian
version in [`docs/costruzione/guida-costruzione.md`](../../docs/costruzione/guida-costruzione.md).
This folder generates the SVG figures and the two PDFs (cover, text, 1:1 pattern on four A4 sheets).

```bash
cd tools/guida
npm install
npm run build        # figure.mjs (SVGs in docs/costruzione/img and img/en) + PDFs in Italian and English
npm run pdf          # Italian PDF only
npm run pdf:en       # English PDF only
```

It needs Chrome or Chromium: if it is not in a standard location, set it with `CHROME_PATH=/path/to/chrome`.

- `geometria.mjs`: the star (two squares rotated by 45°), seam allowance, measurements. `node geometria.mjs` prints the numbers.
- `figure.mjs`: block diagram, circuit diagram, centre of the dapo, spoke, pattern, seam, layers, POV.
  Every figure comes out in Italian and, through the table in `figure-en.mjs`, in English. If you change or add
  a label in a figure, add its translation to `figure-en.mjs`: the script lists the labels with no translation and exits with an error.
- `build.mjs`: Markdown → HTML → PDF with headless Chrome; the circuit diagram goes on a full, rotated page.
  `node build.mjs en` uses the English text, the figures in `img/en/` and the English labels on the cover and pattern.
