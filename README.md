# PEBBLE PAINT PLUGIN

Draw on your phone. See it live on your Pebble.

This app is based on [Pebble Paint](https://github.com/iginoc/pebble-paint).
It is a watchapp and a plugin in one package.

## How to use

1. Open PEBBLE PAINT PLUGIN on your watch.
2. Open its Settings page in the Pebble app on your phone.
3. Draw with your finger. Every stroke appears on the watch at the same time.

Brushes are on the left. Colors are on the right. The palette icon opens a
custom color picker. **Pulisci** clears the drawing and sets the background
to the selected color. **Fine** saves and closes the editor.

Keep the app open on the watch while you draw. It needs to be open to receive
your strokes.

## Plugin

When you tap **Fine**, the drawing is also saved in the plugin. Other Pebble
apps and watchfaces can read it as an image, for example as a background.
Tap **Rimuovi disegno dal plugin** to remove it.

For developers: read the single instance of `image/drawing` with
`properties: ['picture']` and `iconPixelSize: { w: 200, h: 228 }`. Use your
own layer size instead. The bitmap is in `properties.picture.image`
(4 bpp, up to 16 Pebble colors). No saved drawing means no instances.

## Build and test

```sh
npm test
pebble build
pebble install --phone <ip-address>
```

It builds for all Pebble platforms: Aplite, Basalt, Chalk, Diorite, Emery,
Flint and Gabbro. The editor adapts to your watch screen size and shape.

Plugins are off by default. Turn them on in the Pebble app under
Settings → Plugins.

## Files

```
src/c/PebblePaint.c    Watch app: draws the strokes on screen
src/pkjs/index.js      Phone bridge: sends strokes to the watch
src/plugin/index.js    Plugin: shares the saved drawing as an image
src/config.html        Drawing editor (Settings page)
src/icon.svg           Plugin icon
package.json           App and plugin manifest
wscript                Build rules
test/plugin.test.cjs   Plugin tests
```
