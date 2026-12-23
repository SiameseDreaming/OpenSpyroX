// Flat XDVDFS volume for the four verified game files. Keep the payloads
// as Blobs: signed 32-bit offsets cannot address the end of this image.
export function xiso(files) {
    const sector = 2048;
    const root = 264;
    const header = new Uint8Array((root + 1) * sector);
    const view = new DataView(header.buffer);
    const text = (offset, value) => header.set(new TextEncoder().encode(value), offset);
    const parts = [header];
    let cursor = root * sector;
    let nextSector = root + 1;
    header.fill(255, cursor);

    // Children are offsets in four-byte units relative to the directory.
    function directory(entries) {
        if (!entries.length) return 0;
        const mid = Math.floor(entries.length / 2);
        const [name, file] = entries[mid];
        const pos = cursor;
        cursor += Math.ceil((14 + name.length) / 4) * 4;
        if (cursor > header.length || !/^[A-Za-z0-9.-]{1,255}$/.test(name))
            throw Error('Unsupported Xbox directory entry.');
        view.setUint32(pos + 4, nextSector, true);
        view.setUint32(pos + 8, file.size, true);
        header[pos + 12] = 0x20;
        header[pos + 13] = name.length;
        text(pos + 14, name);
        const sectors = Math.ceil(file.size / sector);
        parts.push(file, new Uint8Array(sectors * sector - file.size).fill(255));
        nextSector += sectors;
        view.setUint16(pos, directory(entries.slice(0, mid)), true);
        view.setUint16(pos + 2, directory(entries.slice(mid + 1)), true);
        return (pos - root * sector) / 4;
    }
    directory(files.toSorted(([a], [b]) => a.toUpperCase() < b.toUpperCase() ? -1 : 1));
    const sectors = Math.ceil(nextSector / 32) * 32;
    parts.push(new Uint8Array((sectors - nextSector) * sector));

    // ISO volume descriptor and terminator, followed by the Xbox descriptor.
    const iso = 16 * sector;
    header[iso] = 1;
    text(iso + 1, 'CD001');
    header[iso + 6] = 1;
    view.setUint32(iso + 80, sectors, true);
    view.setUint32(iso + 84, sectors);
    for (const [offset, value] of [[120, 1], [124, 1], [128, sector]]) {
        view.setUint16(iso + offset, value, true);
        view.setUint16(iso + offset + 2, value);
    }
    header.fill(32, iso + 190, iso + 813);
    for (let i = iso + 813; i < iso + 881; i += 17) header.fill(48, i, i + 16);
    header[iso + 881] = 1;
    header[iso + sector] = 255;
    text(iso + sector + 1, 'CD001');
    header[iso + sector + 6] = 1;
    const xbox = 32 * sector;
    text(xbox, 'MICROSOFT*XBOX*MEDIA');
    text(xbox + sector - 20, 'MICROSOFT*XBOX*MEDIA');
    view.setUint32(xbox + 20, root, true);
    view.setUint32(xbox + 24, cursor - root * sector, true);
    view.setBigUint64(xbox + 28, BigInt(Date.now()) * 10000n + 116444736000000000n, true);
    return new Blob(parts, {type:'application/octet-stream'});
}
