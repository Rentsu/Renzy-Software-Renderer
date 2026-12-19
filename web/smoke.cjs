const assert = require('node:assert/strict');
const path = require('node:path');
const createRenderer = require('./dist/renderer.js');

async function main() {
    const renderer = await createRenderer({
        locateFile: (file) => path.join(__dirname, 'dist', file)
    });
    assert.equal(renderer._renderer_frame(0, 0, 5), 0);
    assert.equal(renderer._renderer_init(0, 10), 0);
    const width = 160;
    const height = 120;
    assert.equal(renderer._renderer_init(width, height), 1);

    const size = width * height * 4;
    const first = renderer._renderer_frame(0.6, 0.3, 5);
    assert.ok(first);
    const pixels = renderer.HEAPU8.slice(first, first + size);
    assert.equal(pixels.length, size);
    for (let i = 3; i < size; i += 4) {
        assert.equal(pixels[i], 255);
    }

    const next = renderer._renderer_frame(1.2, 0.3, 5);
    assert.ok(next);
    assert.notDeepEqual(
        pixels,
        renderer.HEAPU8.slice(next, next + size)
    );
    console.log('WebAssembly renderer smoke test passed.');
}

main().catch((error) => {
    console.error(error);
    process.exitCode = 1;
});
