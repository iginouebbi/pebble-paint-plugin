# PEBBLE PAINT PLUGIN

Watchapp + plugin Pebble derivato dall'app [Pebble Paint](https://github.com/iginoc/pebble-paint),
con la parte plugin strutturata come il demo [Image](https://github.com/coredevices/pebble-apps/tree/main/image)
di Core Devices.

La funzione principale è quella originale: apri PEBBLE PAINT PLUGIN sul watch,
poi la sua pagina **Impostazioni** nell'app Pebble, e disegni dal telefono
**in tempo reale** su entrambi gli schermi (pennelli a sinistra, colori a
destra, tavolozza per il colore personalizzato, **Pulisci** azzera e imposta
lo sfondo). L'app deve restare aperta sul watch per ricevere i tratti live.

In più, con **Fine** il disegno viene anche pubblicato come sorgente immagine
del plugin: le app e le watchface compatibili possono leggerlo e mostrarlo,
per esempio come sfondo. **Rimuovi disegno dal plugin** interrompe le nuove
letture e aggiorna gli iscritti.

## Per gli sviluppatori

Leggi la singola istanza di `image/drawing` con `properties: ['picture']` e
`iconPixelSize: { w: 200, h: 228 }`, sostituendo le dimensioni del tuo layer.
La bitmap è in `properties.picture.image` (4 bpp, palette fino a 16 colori
Pebble). Nessun disegno salvato significa nessuna istanza. Salvare un nuovo
disegno mantiene lo stesso instance ID (`drawing`) e aggiorna gli iscritti.
Il disegno è conservato come lista di tratti vettoriali, quindi la bitmap
viene rasterizzata alla dimensione esatta richiesta, inclusi schermi interi
200 × 228 e 260 × 260.

## Build e test

```sh
npm test
pebble build
```

I plugin sono disattivati di default: attivarli nell'app Pebble in
Impostazioni → Plugin, poi Apps → Plugins → My Plugins → PEBBLE PAINT PLUGIN
→ Settings.

## Struttura

```
src/c/PebblePaint.c   Rendering live sul watch
src/pkjs/index.js     Bridge configmessage e coda AppMessage (disegno live)
src/plugin/index.js   Script del plugin: sorgente image/drawing e handler config
src/config.html       Editor di disegno (pagina impostazioni)
src/icon.svg          Icona del plugin
package.json          Manifest: projectType plugin, UUID, sorgenti dichiarate
wscript               Build watchapp + plugin
test/plugin.test.cjs  Test dello script del plugin
```
