// Run one compiled test with no directories or environment exposed to the module.
const fs = require('node:fs');
const { WASI } = require('node:wasi');
const args = process.argv.slice(2);
const wasi = new WASI({ version: 'preview1', args, env: {}, preopens: {} });
const test = new WebAssembly.Module(fs.readFileSync(args[0]));
const instance = new WebAssembly.Instance(test, wasi.getImportObject());
process.exitCode = wasi.start(instance);
