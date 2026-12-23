import {chromium} from 'playwright';
import {resolve} from 'node:path';
import assert from 'node:assert/strict';

const [bin, cue, output] = process.argv.slice(2);
assert(output && /\.(zip|iso)$/.test(output), 'Expected BIN CUE output.zip or output.iso');
const emulator = output.endsWith('.iso');
const browser = await chromium.launchPersistentContext('', {headless:true});
try {
    const page = await browser.newPage();
    const requests = [];
    await page.route('**/*', route => {
        const url = new URL(route.request().url());
        assert.equal(url.origin, 'https://builder.test');
        assert.equal(route.request().method(), 'GET');
        const file = url.pathname.slice(1);
        assert(['index.html','worker.js','app.js',emulator ? 'xemu.wasm' : 'converter.wasm'].includes(file));
        requests.push(file);
        return route.fulfill({path:resolve('build/site', file)});
    });
    page.on('pageerror', console.error);
    page.on('console', m => console.log(m.text()));
    await page.goto('https://builder.test/index.html');
    const format = page.locator('#format');
    assert.equal(await format.inputValue(), 'xbox');
    if (emulator) await format.selectOption('xemu');
    const button = page.locator('button');
    const status = page.getByRole('status');
    async function run(image, sheet) {
        await page.locator('#bin').setInputFiles(image);
        await page.locator('#cue').setInputFiles(sheet);
        await button.click();
        await page.waitForFunction(() => !document.querySelector('button').disabled, null, {timeout:240000});
        console.log(await status.textContent());
    }
    const small = (name, text) => ({name,mimeType:'application/octet-stream',buffer:Buffer.from(text)});
    const sheet = small('test.cue','FILE "test.bin" BINARY\n TRACK 01 MODE2/2352\n INDEX 01 00:00:00');
    for (const [image, file, expected] of [
        [small('test.bin','x'), small('test.cue','invalid'), /single-track/],
        [small('wrong.bin','x'), sheet, /named/],
        [small('test.bin','x'), sheet, /Unsupported/]
    ]) {
        await run(image, file);
        assert.match(await status.textContent(), expected);
        assert(await page.locator('#download').isHidden());
    }
    if (process.env.INVALID_BIN) {
        await run(resolve(process.env.INVALID_BIN), sheet);
        assert.match(await status.textContent(), /Unsupported/);
        assert(await page.locator('#download').isHidden());
    }
    await run(resolve(bin),resolve(cue));
    assert.match(await status.textContent(), /four files verified/);
    const download = page.waitForEvent('download');
    await page.locator('#download').click();
    const file = await download;
    assert.equal(file.suggestedFilename(), emulator ? 'OpenSpyroX-xemu.iso' : 'OpenSpyroX.zip');
    await file.saveAs(resolve(output));
    await format.selectOption(emulator ? 'xbox' : 'xemu');
    assert(await page.locator('#download').isHidden());
    console.log('Downloaded', file.suggestedFilename(), requests);
} finally {
    await browser.close();
}
