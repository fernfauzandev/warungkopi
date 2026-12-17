#!/usr/bin/env node
const fs = require('fs');
const path = require('path');
const vm = require('vm');

const root = path.resolve(__dirname, '../..');
const corePath = path.join(root, 'web/core.js');
const datasetPath = path.join(root, 'web/dataset.js');

function fail(msg) {
  console.error('FAIL:', msg);
  process.exit(1);
}

if (!fs.existsSync(corePath)) fail('web/core.js tidak ditemukan');
if (!fs.existsSync(datasetPath)) fail('web/dataset.js tidak ditemukan');

const K = require(corePath);
const code = fs.readFileSync(datasetPath, 'utf8');
const sandbox = { window: {} };
vm.createContext(sandbox);
try {
  vm.runInContext(code, sandbox, { filename: 'web/dataset.js' });
} catch (e) {
  fail('web/dataset.js gagal dieksekusi: ' + e.message);
}

const csv = sandbox.window.DATASET_CSV;
if (typeof csv !== 'string') fail('window.DATASET_CSV bukan string (dataset tidak terpasang ke window)');
if (csv.trim() === '') fail('window.DATASET_CSV kosong');

let records;
try {
  records = K.parseCsv(csv);
} catch (e) {
  fail('parseCsv gagal: ' + e.message);
}

if (records.length !== 30) {
  fail('jumlah record bukan 30, dapat: ' + records.length);
}

const res = K.buildRanking(records);
if (!res.ranking || res.ranking.length === 0) fail('ranking kosong');
const top = res.ranking[0];
if (top.id !== 'UMKM002') fail('rank 1 bukan UMKM002, dapat: ' + top.id);
const expected = 93.77;
const tol = 0.005;
if (Math.abs(top.skorAkhir - expected) > tol) {
  fail('skor UMKM002 bukan 93.77 (tol 0.005), dapat: ' + top.skorAkhir);
}

console.log('PASS: web/dataset.js memuat window.DATASET_CSV, 30 record, rank1 UMKM002 S=' + top.skorAkhir.toFixed(6));
