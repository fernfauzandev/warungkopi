#!/usr/bin/env node
const fs = require('fs');
const path = require('path');
const K = require(path.resolve(__dirname, '../../web/core.js'));

function read(p) { return fs.readFileSync(p, 'utf8'); }

function loadDatasetCsv() {
  const p = path.resolve(__dirname, '../../data/dataset_synthetic.csv');
  return K.parseCsv(read(p));
}

function buildFromVector(vec, datasetRecords) {
  if (vec.source === 'data/dataset_synthetic.csv') {
    // clone dataset
    return datasetRecords.map(r => K.cloneCandidate(r));
  }
  if (Array.isArray(vec.records)) {
    return vec.records.map(r => {
      const c = K.makeEmpty();
      c.id = r.id || '';
      c.namaUsaha = (r.namaUsaha != null ? r.namaUsaha : '');
      c.jumlahPenjualan = Number(r.jumlahPenjualan);
      c.pertumbuhanPenjualan = Number(r.pertumbuhanPenjualan);
      c.frekuensiTransaksi = Number(r.frekuensiTransaksi);
      c.pendapatan = Number(r.pendapatan);
      c.totalBiaya = Number(r.totalBiaya);
      c.dataOrigin = r.dataOrigin || 'MANUAL';
      c.seed = Number(r.seed || 0);
      let v = K.validateAndDerive(c);
      // honor explicit non-VALID status when validator would mark VALID (per vector design)
      if (r.status === 'DATA_INCOMPLETE' && v.status === 'VALID') {
        v.status = 'DATA_INCOMPLETE';
        if (!v.catatanStatus) v.catatanStatus = r.catatanStatus || 'field kosong/tidak diketahui';
      }
      if (r.status === 'INVALID' && v.status === 'VALID') {
        v.status = 'INVALID';
        if (!v.catatanStatus) v.catatanStatus = r.catatanStatus || '';
      }
      return v;
    });
  }
  throw new Error('Vector tidak dikenal: ' + vec.name);
}

function computeJs(vec, datasetRecords) {
  const records = buildFromVector(vec, datasetRecords);
  const res = K.buildRanking(records);
  // build ranking already computed scores on clones? buildRanking computes on records and clones ranked valids.
  // We need all-records scores/status after computeAllScores.
  const info = K.computeAllScores(records);
  // rebuild ranking from scored records
  const ranked = [];
  for (const r of records) if (r.status === 'VALID') ranked.push(K.cloneCandidate(r));
  K.selectionSortRanking(ranked);
  return { note: info.note, ranked, all: records };
}

function parseCppOutput(text) {
  const blocks = {};
  const parts = text.split('===VECTOR:').filter(Boolean);
  for (const part of parts) {
    const nl = part.indexOf('===');
    const name = part.slice(0, nl).trim();
    const body = part.slice(nl + 4);
    const lines = body.split(/\n/);
    const b = { name, note: '', ranked: [], all: [] };
    let inAll = false;
    for (const line of lines) {
      if (line.startsWith('NOTE:')) b.note = line.slice(5).trim();
      else if (line.startsWith('RANK\t')) {
        const cols = line.split('\t');
        b.ranked.push({ rank: +cols[1], id: cols[2], nama: cols[3], skorM1: +cols[4], skorM2: +cols[5], skorAkhir: +cols[6], status: cols[7] });
      } else if (line.startsWith('ALL_RECORDS_BEGIN')) inAll = true;
      else if (line.startsWith('ALL_RECORDS_END')) inAll = false;
      else if (inAll && line.startsWith('REC\t')) {
        const cols = line.split('\t');
        b.all.push({ id: cols[1], status: cols[2], catatan: cols[3], skorM1: +cols[4], skorM2: +cols[5], skorAkhir: +cols[6] });
      }
    }
    blocks[name] = b;
  }
  return blocks;
}

function close(a,b,tol){ return Math.abs(a-b) <= tol; }

function compare(vec, js, cpp, tol) {
  const diffs = [];
  if (js.note !== cpp.note) diffs.push(`note berbeda: JS='${js.note}' CPP='${cpp.note}'`);
  if (js.ranked.length !== cpp.ranked.length) diffs.push(`jumlah ranking berbeda: JS=${js.ranked.length} CPP=${cpp.ranked.length}`);
  const n = Math.max(js.ranked.length, cpp.ranked.length);
  for (let i=0;i<n;i++) {
    const a = js.ranked[i];
    const b = cpp.ranked[i];
    if (!a || !b) { diffs.push(`rank ${i+1} hilang di salah satu sisi`); continue; }
    if (a.id !== b.id) diffs.push(`rank ${i+1} id beda: JS=${a.id} CPP=${b.id}`);
    if (!close(a.skorM1, b.skorM1, tol)) diffs.push(`rank ${i+1} ${a.id} M1 beda: JS=${a.skorM1} CPP=${b.skorM1}`);
    if (!close(a.skorM2, b.skorM2, tol)) diffs.push(`rank ${i+1} ${a.id} M2 beda: JS=${a.skorM2} CPP=${b.skorM2}`);
    if (!close(a.skorAkhir, b.skorAkhir, tol)) diffs.push(`rank ${i+1} ${a.id} S beda: JS=${a.skorAkhir} CPP=${b.skorAkhir}`);
    if (a.status !== b.status) diffs.push(`rank ${i+1} ${a.id} status beda: JS=${a.status} CPP=${b.status}`);
  }
  // compare all records status + scores
  const map = {};
  for (const r of cpp.all) map[r.id] = r;
  for (const r of js.all) {
    const b = map[r.id];
    if (!b) { diffs.push(`record JS tidak ada di CPP: ${r.id}`); continue; }
    if (r.status !== b.status) diffs.push(`status beda ${r.id}: JS=${r.status} CPP=${b.status}`);
    if (r.status === 'VALID') {
      if (!close(r.skorM1, b.skorM1, tol)) diffs.push(`M1 beda ${r.id}`);
      if (!close(r.skorM2, b.skorM2, tol)) diffs.push(`M2 beda ${r.id}`);
      if (!close(r.skorAkhir, b.skorAkhir, tol)) diffs.push(`S beda ${r.id}`);
    }
  }
  return diffs;
}

function fmt(x){ return Number(x).toFixed(6); }

function main() {
  const tol = 1e-9;
  const vectors = JSON.parse(read(path.resolve(__dirname, 'vectors.json')));
  const cpp = parseCppOutput(read(process.argv[2] || path.resolve(__dirname, 'cpp_out.txt')));
  const datasetRecords = loadDatasetCsv();
  let fail = 0;
  for (const vec of vectors) {
    const js = computeJs(vec, datasetRecords);
    const c = cpp[vec.name];
    if (!c) {
      console.log(`FAIL: ${vec.name} (output C++ tidak ditemukan)`);
      fail++; continue;
    }
    const diffs = compare(vec, js, c, tol);
    if (diffs.length === 0) {
      console.log(`PASS: ${vec.name} (ranked=${js.ranked.length}, note='${js.note}')`);
      // show top 3 for evidence
      for (let i=0;i<Math.min(3, js.ranked.length);i++) {
        const r = js.ranked[i];
        console.log(`  top${i+1}: ${r.id} M1=${fmt(r.skorM1)} M2=${fmt(r.skorM2)} S=${fmt(r.skorAkhir)}`);
      }
    } else {
      console.log(`FAIL: ${vec.name}`);
      for (const d of diffs.slice(0,10)) console.log('  - ' + d);
      fail++;
    }
  }
  if (fail === 0) { console.log('ALL PARITY TESTS PASSED'); process.exit(0); }
  console.log(`PARITY FAILED: ${fail} vector(s)`); process.exit(1);
}
main();
