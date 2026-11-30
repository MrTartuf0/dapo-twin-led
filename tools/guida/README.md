# Guida di costruzione: figure e PDF

Il testo sta in [`docs/costruzione/guida-costruzione.md`](../../docs/costruzione/guida-costruzione.md), la versione
inglese in [`docs/costruzione/build-guide.md`](../../docs/costruzione/build-guide.md).
Questa cartella genera le figure SVG e i due PDF (copertina, testo, cartamodello 1:1 su quattro fogli A4).

```bash
cd tools/guida
npm install
npm run build        # figure.mjs (SVG in docs/costruzione/img e img/en) + PDF in italiano e in inglese
npm run pdf          # solo il PDF italiano
npm run pdf:en       # solo il PDF inglese
```

Serve Chrome o Chromium: se non è in un percorso standard, impostalo con `CHROME_PATH=/percorso/chrome`.

- `geometria.mjs`: la stella (due quadrati ruotati di 45°), margine di cucitura, misure. `node geometria.mjs` stampa i numeri.
- `figure.mjs`: schema a blocchi, schema elettrico, centro della dapo, raggio, cartamodello, cucitura, strati, POV.
  Ogni figura esce in italiano e, con la tabella di `figure-en.mjs`, in inglese. Se cambi o aggiungi una scritta
  in una figura, aggiungi la traduzione in `figure-en.mjs`: lo script elenca le scritte senza traduzione ed esce con errore.
- `build.mjs`: Markdown → HTML → PDF con Chrome headless; lo schema elettrico va su una pagina intera ruotata.
  `node build.mjs en` usa il testo inglese, le figure di `img/en/` e le scritte inglesi di copertina e cartamodello.
