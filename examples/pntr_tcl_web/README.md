# pntr_tcl_web

The [pntr_tcl sandbox](https://robloach.github.io/pntr_tcl/): write a Tcl script on the left, and see the image it draws on the right, in the browser. pntr_tcl is built with [Emscripten](https://emscripten.org), and runs in a Web Worker, so a slow script doesn't freeze the page. The link has the script in it, to share.

Scripts run as `sandbox.tcl`, next to the [samples](samples), with the Tuffy font as `tuffy.ttf`. Each runs at most 1000000 commands, so one that never ends, like `while 1 {}`, fails rather than hanging.

## Build

With [Emscripten](https://emscripten.org/docs/getting_started/downloads.html) and [Node.js](https://nodejs.org):

```bash
npm install
npm run build
npm start
```

Then open http://localhost:8080. `npm run build` puts the page together in `dist/`.

## Deploy

[.github/workflows/web.yml](../../.github/workflows/web.yml) deploys it to GitHub Pages on each push to main. To deploy it yourself, to the gh-pages branch:

```bash
npm run deploy
```
