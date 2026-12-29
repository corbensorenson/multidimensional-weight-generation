// Build glue only. Read the UI as text and never execute the HTML.
import {readFileSync as read, writeFileSync as write} from 'node:fs';
import {createHash} from 'node:crypto';
import assert from 'node:assert/strict';

const [action, dir, output] = process.argv.slice(2);
const sha = bytes => createHash('sha256').update(bytes).digest('hex');
const packet = read('../fr4c-q16.bin');
assert.equal(sha(packet), 'd38ad5a6f5b334926d51bba45f7d10696a20c9af07eadaf00579fe35656b8f7a');

if (action === 'pack') {
    // Encode four signed displacements in base 65536. Leave the linear tail alone.
    const table = read(dir + '/table');
    assert.equal(sha(table), '78496e724a052f54ebec0c2ac93e949ebdb60717a6491cd7211497d3cb78cc9d');
    table.write('SD06');
    for (let off = 8; off < table.length - 388; off += 8) {
        let word = 0n;
        for (let i = 3; i >= 0; i--)
            word = (word << 16n) + BigInt(table.readInt16LE(off + 2*i));
        table.writeBigUInt64LE(BigInt.asUintN(64, word), off);
    }
    assert.equal(sha(table), '0388d4d88c7e349f50a0038cf8df8608a59babcaa5549ccfa94f5105c33643fb');
    write(dir + '/packed', table, {flag:'wx'});
} else if (action === 'embed') {
    const page = read('../rook.html', 'utf8');
    const marker = 'const DATA=';
    const start = page.indexOf(marker) + marker.length;
    const end = page.indexOf(';\n', start);
    assert(start >= marker.length && end > start);
    const data = JSON.parse(page.slice(start, end));
    assert.equal(data.model, packet.toString('base64'));
    assert.equal(data.wasm.length, 4);
    assert.equal(data.positions.length, 14);
    const before = JSON.stringify(data.wasm);
    assert(page.slice(start, end).includes(before));
    assert.equal(page.lastIndexOf(before), page.indexOf(before));
    const modules = ['q0','q48','q80','full'].map(policy => {
        const bytes = read(dir + '/' + policy + '.wasm');
        const program = new WebAssembly.Module(bytes);
        assert.equal(WebAssembly.Module.imports(program).length, 0);
        const names = WebAssembly.Module.exports(program).map(e => e.name).sort();
        assert.deepEqual(names, ['__data_end','__heap_base','addr','memory','solve','trace']);
        for (const path of [dir, process.cwd()]) assert(!bytes.includes(path));
        assert(bytes.includes(policy === 'full' ? read(dir + '/packed') : packet));
        console.log(policy, bytes.length, sha(bytes));
        return bytes.toString('base64');
    });
    const result = page.replace(before, JSON.stringify(modules));
    write(output, result, {flag:'wx'});
    console.log('HTML', Buffer.byteLength(result), sha(result));
} else {
    assert.equal(action, 'input');
}
