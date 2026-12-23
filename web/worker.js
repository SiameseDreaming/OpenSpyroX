import {xiso} from './xiso.js';
import {sha256} from '@noble/hashes/sha256';
import {bytesToHex} from '@noble/hashes/utils';
import {Zip, ZipPassThrough} from 'fflate';
import hashes from '../build/web/hashes.json';

const chunkSize = 4 * 1024 * 1024;
const status = (text, percent) => postMessage({text, percent});
const cueText = 'FILE "Data.pak" BINARY\r\n  TRACK 01 MODE2/2352\r\n    INDEX 01 00:00:00\r\n';

// Audio writes alternate between eight distant regions. Freeze completed
// chunks as Blobs so the browser can spool them outside the JS heap.
class Pack {
    chunks = [];
    used = [];
    write(offset, bytes) {
        while (bytes.length) {
            const i = Math.floor(offset / chunkSize);
            const start = offset % chunkSize;
            const count = Math.min(bytes.length, chunkSize - start);
            const part = this.chunks[i] ??= new Uint8Array(chunkSize);
            part.set(bytes.subarray(0, count), start);
            this.used[i] = (this.used[i] || 0) + count;
            if (this.used[i] === chunkSize) this.chunks[i] = new Blob([part]);
            offset += count;
            bytes = bytes.subarray(count);
        }
    }
    finish() {
        const last = this.chunks.length - 1;
        if (this.used[last] < chunkSize)
            this.chunks[last] = new Blob([this.chunks[last].subarray(0, this.used[last])]);
        return this.chunks;
    }
}

async function archive(files, emulator) {
    const parts = [];
    const zip = !emulator && new Zip((err, data) => {
        if (err) throw err;
        parts.push(new Blob([data]));
    });
    let done = 0;
    const total = files.reduce((sum, [,,chunks]) => sum + chunks.length, 0);
    for (const [name, expected, chunks] of files) {
        const hash = sha256.create();
        const entry = zip && new ZipPassThrough('OpenSpyroX/' + name);
        if (zip) zip.add(entry);
        for (let i = 0; i < chunks.length; i++) {
            const bytes = new Uint8Array(await chunks[i].arrayBuffer());
            if (zip) chunks[i] = null;
            hash.update(bytes);
            if (zip) entry.push(bytes, i === chunks.length - 1);
            if (++done % 8 === 0) status('Verifying ' + name, 60 + 39 * done / total);
        }
        if (bytesToHex(hash.digest()) !== expected) throw Error(name + ' failed verification.');
    }
    if (emulator) return xiso(files.map(([name,,chunks]) => [name, new Blob(chunks)]));
    zip.end();
    return new Blob(parts, {type:'application/zip'});
}

async function build({bin, cue, emulator}) {
    if (cue.size > 16384) throw Error('CUE file is too large.');
    const match = /^\s*FILE\s+"([^"\\/:\0\r\n]+)"\s+BINARY\s+TRACK\s+01\s+MODE2\/2352\s+INDEX\s+01\s+00:00:00\s*$/i.exec(await cue.text());
    if (!match) throw Error('Use the original single-track MODE2/2352 CUE.');
    if (match[1].toLowerCase() !== bin.name.toLowerCase())
        throw Error('Select the BIN named in the CUE.');
    status('Loading the converter…', 1);
    const packs = [new Pack(), new Pack()];
    const response = await fetch(emulator ? 'xemu.wasm' : 'converter.wasm');
    if (!response.ok) throw Error('Could not load the converter. Reload and try again.');
    // The converter uses only memory streams. Deny real file descriptors.
    const badFd = () => 8;
    const {instance} = await WebAssembly.instantiate(await response.arrayBuffer(), {
        wasi_snapshot_preview1: {fd_close:badFd, fd_seek:badFd, fd_write:badFd},
        builder: {
            progress(page) { status('Building Xbox files…', 25 + 35 * page / wasm.pages()); },
            write(file, offset, address, length) {
                packs[file].write(offset, new Uint8Array(wasm.memory.buffer, address, length));
            }
        }
    });
    const wasm = instance.exports;
    wasm._initialize();
    const invalid = 'Unsupported or damaged BIN. Use the US SCUS-94228 disc.';
    if (bin.size !== wasm.discSize()) throw Error(invalid);
    const ptr = wasm.allocate();
    if (!ptr) throw Error('Insufficient memory. Close other tabs and try again.');
    const hash = sha256.create();
    for (let pos = 0; pos < bin.size; pos += chunkSize) {
        const bytes = new Uint8Array(await bin.slice(pos, pos + chunkSize).arrayBuffer());
        hash.update(bytes);
        new Uint8Array(wasm.memory.buffer, ptr + pos, bytes.length).set(bytes);
        status('Checking disc…', 2 + 23 * pos / bin.size);
    }
    if (bytesToHex(hash.digest()) !== bytesToHex(new Uint8Array(wasm.memory.buffer, wasm.discHash(), 32)))
        throw Error(invalid);
    if (!wasm.convert(ptr)) throw Error('Conversion failed. No ZIP was created.');
    const image = new Uint8Array(wasm.memory.buffer, ptr + bin.size, wasm.imageSize());
    return archive([
        ['default.xbe', emulator ? hashes.xemu : hashes.XBE, [new Blob([image])]],
        ['SCUS-94228.cue', hashes.Cue, [new Blob([cueText])]],
        ['Data.pak', hashes.Data, packs[0].finish()],
        ['Audio.pak', hashes.Audio, packs[1].finish()]
    ], emulator);
}

onmessage = async event => {
    try { postMessage({output:await build(event.data)}); }
    catch (error) {
        postMessage({error:error.name === 'NotReadableError'
            ? 'Could not read disc or temporary files. Use a regular browser window, check free space and reselect both files.'
            : error.message});
    }
};
