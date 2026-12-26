var POINTS_PER_MESSAGE = 12;
var STATE_KEY = 'pebble-paint-state';
var messageOffset = 0;
var drawingColor = 0xFFFFFF;
var drawingWidth = 3;
var canvasBackground = 0x000000;
var watchMessageQueue = Promise.resolve();
var DISPLAY_PROFILES = {
    aplite: { width: 144, height: 168, shape: 'rect' },
    basalt: { width: 144, height: 168, shape: 'rect' },
    chalk: { width: 180, height: 180, shape: 'round' },
    diorite: { width: 144, height: 168, shape: 'rect' },
    emery: { width: 200, height: 228, shape: 'rect' },
    flint: { width: 144, height: 168, shape: 'rect' },
    gabbro: { width: 260, height: 260, shape: 'round' }
};

Pebble.addEventListener('configmessage', function(event) {
    var request = event.data || {};
    var params = request.params || {};

    handleConfigRequest(request.method, params).then(function(result) {
        event.respond({ ok: true, result: result });
    }, function(error) {
        console.log('Richiesta configurazione non riuscita: ' + error.message);
        event.respond({ ok: false, error: error.message });
    });
});

function sendToWatch(payload) {
    return new Promise(function(resolve, reject) {
        Pebble.sendAppMessage(payload, resolve, reject);
    });
}

function queueWatchMessage(payload) {
    var pending = watchMessageQueue.then(function() {
        return sendToWatch(payload);
    });
    watchMessageQueue = pending.catch(function() {});
    return pending;
}

function handleConfigRequest(method, params) {
    if (method === 'load') {
        try {
            var state = JSON.parse(localStorage.getItem(STATE_KEY) || '{"points":[],"color":"ffffff","brushSize":3,"backgroundColor":"000000"}');
            var watchInfo = Pebble.getActiveWatchInfo ? Pebble.getActiveWatchInfo() : null;
            var profile = watchInfo && DISPLAY_PROFILES[watchInfo.platform] || DISPLAY_PROFILES.basalt;
            state.display = profile;
            return Promise.resolve(state);
        } catch (error) {
            return Promise.resolve({ points: [], color: 'ffffff', brushSize: 3, backgroundColor: '000000', display: DISPLAY_PROFILES.basalt });
        }
    }

    if (method === 'begin') {
        drawingColor = parseInt(params.color, 16);
        if (isNaN(drawingColor)) {
            drawingColor = 0xFFFFFF;
        }
        drawingWidth = clampBrushSize(params.brushSize);
        canvasBackground = parseInt(params.backgroundColor, 16);
        if (isNaN(canvasBackground)) {
            canvasBackground = 0x000000;
        }
        messageOffset = 0;
        return queueWatchMessage({
            drawingChunk: '',
            pointOffset: 0,
            drawingColor: drawingColor,
            drawingWidth: drawingWidth,
            canvasBackground: canvasBackground
        });
    }

    if (method === 'color') {
        drawingColor = parseInt(params.color, 16);
        if (isNaN(drawingColor)) {
            drawingColor = 0xFFFFFF;
        }
        return queueWatchMessage({
            drawingChunk: '',
            pointOffset: Math.max(1, messageOffset),
            drawingColor: drawingColor,
            drawingWidth: drawingWidth
        });
    }

    if (method === 'size') {
        drawingWidth = clampBrushSize(params.brushSize);
        return queueWatchMessage({
            drawingChunk: '',
            pointOffset: Math.max(1, messageOffset),
            drawingColor: drawingColor,
            drawingWidth: drawingWidth
        });
    }

    if (method === 'points') {
        var points = Array.isArray(params.points) ? params.points.slice(0, POINTS_PER_MESSAGE) : [];
        var chunk = points.map(encodePoint).join('');
        if (!chunk) {
            return Promise.resolve({ sent: 0 });
        }
        var pointColor = parseInt(params.color, 16);
        if (!isNaN(pointColor)) {
            drawingColor = pointColor;
        }
        drawingWidth = clampBrushSize(params.brushSize);
        messageOffset += points.length;
        return queueWatchMessage({
            drawingChunk: chunk,
            pointOffset: messageOffset,
            drawingColor: drawingColor,
            drawingWidth: drawingWidth
        }).then(function() {
            return { sent: points.length };
        });
    }

    if (method === 'save') {
        var state = {
            points: Array.isArray(params.points) ? params.points : [],
            color: typeof params.color === 'string' ? params.color : 'ffffff',
            brushSize: clampBrushSize(params.brushSize),
            backgroundColor: typeof params.backgroundColor === 'string' ? params.backgroundColor : '000000'
        };
        localStorage.setItem(STATE_KEY, JSON.stringify(state));
        return Promise.resolve({ saved: true });
    }

    return Promise.reject(new Error('Metodo sconosciuto: ' + method));
}

function clampBrushSize(value) {
    var size = parseInt(value, 10);
    if (isNaN(size)) {
        return 3;
    }
    return Math.max(1, Math.min(8, size));
}

function encodePoint(point) {
    if (!point) {
        return 'ffff';
    }
    var x = Math.max(0, Math.min(255, point[0] | 0));
    var y = Math.max(0, Math.min(255, point[1] | 0));
    return encodeByte(x) + encodeByte(y);
}

function encodeByte(value) {
    var hex = value.toString(16);
    return hex.length < 2 ? '0' + hex : hex;
}
