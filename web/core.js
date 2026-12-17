/* Core hitung K13 (tanpa DOM) - logika disamakan dengan C++17.
 * Tidak memakai Array.prototype.sort; selection sort manual.
 */
(function (root, factory) {
  if (typeof module === 'object' && module.exports) module.exports = factory();
  else root.K13 = factory();
})(typeof globalThis !== 'undefined' ? globalThis : this, function () {
  'use strict';

  var EPS = 1e-9;
  var W = {
    jual: 0.50, tumbuh: 0.30, freq: 0.20,
    untung: 0.50, eff: 0.30, margin: 0.20,
    m1: 0.50, m2: 0.50
  };

  function trim(s) {
    return String(s == null ? '' : s).replace(/^\s+|\s+$/g, '');
  }

  function isFiniteNumber(x) {
    return typeof x === 'number' && isFinite(x) && !isNaN(x);
  }

  function hasUnsafeNameChars(name) {
    for (var i = 0; i < name.length; i++) {
      var ch = name[i];
      if (ch === ',' || ch === '"' || ch === '\n' || ch === '\r') return true;
    }
    return false;
  }

  function isValidIdChars(id) {
    if (!id || id.length === 0) return false;
    for (var i = 0; i < id.length; i++) {
      var ch = id[i];
      var ok = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
               (ch >= '0' && ch <= '9') || ch === '-' || ch === '_';
      if (!ok) return false;
    }
    return true;
  }

  function parseNumberField(raw) {
    var t = trim(raw);
    if (t === '') return { kind: 'EMPTY', value: 0 };
    // tolak format aneh: hanya angka, titik, tanda minus/plus
    if (!/^[+-]?(\d+(\.\d*)?|\.\d+)$/.test(t)) return { kind: 'BAD', value: 0 };
    var v = Number(t);
    if (!isFiniteNumber(v)) return { kind: 'BAD', value: 0 };
    return { kind: 'OK', value: v };
  }

  function parseIntField(raw) {
    var t = trim(raw);
    if (t === '') return { kind: 'EMPTY', value: 0 };
    if (!/^[+-]?\d+$/.test(t)) return { kind: 'BAD', value: 0 };
    var v = Number(t);
    if (!Number.isInteger(v)) return { kind: 'BAD', value: 0 };
    return { kind: 'OK', value: v };
  }

  function makeEmpty() {
    return {
      id: '', namaUsaha: '',
      jumlahPenjualan: 0, pertumbuhanPenjualan: 0, frekuensiTransaksi: 0,
      pendapatan: 0, totalBiaya: 0,
      keuntunganBersih: 0, efisiensiBiaya: 0, marginKeuntungan: 0,
      status: 'DATA_INCOMPLETE', catatanStatus: '',
      skorM1: 0, skorM2: 0, skorAkhir: 0,
      dataOrigin: 'MANUAL', seed: 0
    };
  }

  function cloneCandidate(c) {
    var r = makeEmpty();
    var k;
    for (k in c) { if (Object.prototype.hasOwnProperty.call(c, k)) r[k] = c[k]; }
    return r;
  }

  function validateAndDerive(input) {
    var c = cloneCandidate(input);
    c.status = 'VALID';
    c.catatanStatus = '';

    if (trim(c.id) === '' || trim(c.namaUsaha) === '') {
      c.status = 'DATA_INCOMPLETE';
      c.catatanStatus = 'field wajib kosong';
      return c;
    }
    // validasi ID pada nilai mentah (tanpa trim)
    if (!isValidIdChars(c.id)) {
      c.status = 'INVALID';
      c.catatanStatus = 'id mengandung karakter terlarang';
      return c;
    }
    if (hasUnsafeNameChars(c.namaUsaha)) {
      c.status = 'INVALID';
      c.catatanStatus = 'namaUsaha mengandung koma/kutip/newline';
      return c;
    }
    if (!isFiniteNumber(c.jumlahPenjualan) || !isFiniteNumber(c.pertumbuhanPenjualan) ||
        !isFiniteNumber(c.pendapatan) || !isFiniteNumber(c.totalBiaya)) {
      c.status = 'INVALID';
      c.catatanStatus = 'nilai numerik non-finite';
      return c;
    }
    if (c.jumlahPenjualan < 0 || c.frekuensiTransaksi < 0) {
      c.status = 'INVALID';
      c.catatanStatus = 'nilai penjualan/frekuensi negatif';
      return c;
    }
    if (c.pendapatan < 0 || c.totalBiaya < 0) {
      c.status = 'INVALID';
      c.catatanStatus = 'pendapatan/totalBiaya negatif';
      return c;
    }
    if (c.totalBiaya === 0) {
      c.status = 'INVALID';
      c.catatanStatus = 'totalBiaya nol';
      return c;
    }
    if (c.pendapatan === 0) {
      c.status = 'INVALID';
      c.catatanStatus = 'pendapatan nol';
      return c;
    }
    c.keuntunganBersih = c.pendapatan - c.totalBiaya;
    c.efisiensiBiaya = (c.keuntunganBersih / c.totalBiaya) * 100.0;
    c.marginKeuntungan = (c.keuntunganBersih / c.pendapatan) * 100.0;
    if (!isFiniteNumber(c.keuntunganBersih) || !isFiniteNumber(c.efisiensiBiaya) || !isFiniteNumber(c.marginKeuntungan)) {
      c.status = 'INVALID';
      c.catatanStatus = 'hasil turunan non-finite';
      return c;
    }
    return c;
  }

  function splitCsvLine(line) {
    // CSV sederhana (tanpa quoted comma) sesuai format proyek
    var cols = [];
    var cur = '';
    for (var i = 0; i < line.length; i++) {
      var ch = line[i];
      if (ch === ',') { cols.push(cur); cur = ''; }
      else cur += ch;
    }
    cols.push(cur);
    return cols;
  }

  function parseCsv(text) {
    var lines = String(text).replace(/\r\n/g, '\n').replace(/\r/g, '\n').split('\n');
    var out = [];
    var headerSeen = false;
    for (var li = 0; li < lines.length; li++) {
      var line = lines[li];
      if (trim(line) === '') continue;
      var cols = splitCsvLine(line);
      if (!headerSeen) { headerSeen = true; continue; }
      if (cols.length !== 14) throw new Error('Jumlah kolom salah pada baris ' + (li + 1));
      var c = makeEmpty();
      c.id = trim(cols[0]);
      c.namaUsaha = trim(cols[1]);
      var p;
      var bad = false; var emptyNum = false;
      p = parseNumberField(cols[2]); if (p.kind === 'BAD') bad = true; else if (p.kind === 'EMPTY') { emptyNum = true; p.value = 0; } c.jumlahPenjualan = p.value;
      p = parseNumberField(cols[3]); if (p.kind === 'BAD') bad = true; else if (p.kind === 'EMPTY') { emptyNum = true; p.value = 0; } c.pertumbuhanPenjualan = p.value;
      p = parseIntField(cols[4]);    if (p.kind === 'BAD') bad = true; else if (p.kind === 'EMPTY') { emptyNum = true; p.value = 0; } c.frekuensiTransaksi = p.value;
      p = parseNumberField(cols[5]); if (p.kind === 'BAD') bad = true; else if (p.kind === 'EMPTY') { emptyNum = true; p.value = 0; } c.pendapatan = p.value;
      p = parseNumberField(cols[6]); if (p.kind === 'BAD') bad = true; else if (p.kind === 'EMPTY') { emptyNum = true; p.value = 0; } c.totalBiaya = p.value;
      p = parseNumberField(cols[7]); if (p.kind === 'BAD') bad = true; else if (p.kind === 'EMPTY') { emptyNum = true; p.value = 0; } c.keuntunganBersih = p.value;
      p = parseNumberField(cols[8]); if (p.kind === 'BAD') bad = true; else if (p.kind === 'EMPTY') { emptyNum = true; p.value = 0; } c.efisiensiBiaya = p.value;
      p = parseNumberField(cols[9]); if (p.kind === 'BAD') bad = true; else if (p.kind === 'EMPTY') { emptyNum = true; p.value = 0; } c.marginKeuntungan = p.value;
      c.status = trim(cols[10]);
      c.catatanStatus = trim(cols[11]);
      c.dataOrigin = trim(cols[12]) || 'MANUAL';
      var ps = parseIntField(cols[13]);
      if (ps.kind === 'BAD') throw new Error('Seed tidak valid pada baris ' + (li + 1));
      c.seed = (ps.kind === 'EMPTY') ? 0 : ps.value;
      if (bad || trim(c.id) === '' || !isValidIdChars(c.id)) throw new Error('Kolom angka/ID tidak valid pada baris ' + (li + 1));
      var derived;
      if (emptyNum || c.status === 'DATA_INCOMPLETE' || trim(c.namaUsaha) === '') {
        derived = cloneCandidate(c);
        derived.status = 'DATA_INCOMPLETE';
        if (!derived.catatanStatus) derived.catatanStatus = 'field kosong/tidak diketahui';
      } else {
        derived = validateAndDerive(c);
      }
      // cek duplikat
      for (var k = 0; k < out.length; k++) {
        if (out[k].id === derived.id) throw new Error('ID duplikat pada baris ' + (li + 1) + ': ' + derived.id);
      }
      out.push(derived);
    }
    if (!headerSeen) throw new Error('File CSV kosong');
    return out;
  }

  function normalizeBenefit(x, minv, maxv) {
    if (maxv === minv) return 50.0;
    return 100.0 * (x - minv) / (maxv - minv);
  }

  function computeM1Scores(records) {
    var have = false;
    var minJ=0,maxJ=0,minT=0,maxT=0,minF=0,maxF=0;
    var i, r;
    for (i = 0; i < records.length; i++) {
      r = records[i];
      if (r.status !== 'VALID') continue;
      var f = r.frekuensiTransaksi;
      if (!have) { minJ=maxJ=r.jumlahPenjualan; minT=maxT=r.pertumbuhanPenjualan; minF=maxF=f; have = true; }
      else {
        if (r.jumlahPenjualan < minJ) minJ = r.jumlahPenjualan;
        if (r.jumlahPenjualan > maxJ) maxJ = r.jumlahPenjualan;
        if (r.pertumbuhanPenjualan < minT) minT = r.pertumbuhanPenjualan;
        if (r.pertumbuhanPenjualan > maxT) maxT = r.pertumbuhanPenjualan;
        if (f < minF) minF = f;
        if (f > maxF) maxF = f;
      }
    }
    if (!have) return;
    for (i = 0; i < records.length; i++) {
      r = records[i];
      if (r.status !== 'VALID') continue;
      var sJ = normalizeBenefit(r.jumlahPenjualan, minJ, maxJ);
      var sT = normalizeBenefit(r.pertumbuhanPenjualan, minT, maxT);
      var sF = normalizeBenefit(r.frekuensiTransaksi, minF, maxF);
      r.skorM1 = W.jual * sJ + W.tumbuh * sT + W.freq * sF;
    }
  }

  function computeM2Scores(records) {
    var have = false;
    var minU=0,maxU=0,minE=0,maxE=0,minM=0,maxM=0;
    var i, r;
    for (i = 0; i < records.length; i++) {
      r = records[i];
      if (r.status !== 'VALID') continue;
      if (!have) { minU=maxU=r.keuntunganBersih; minE=maxE=r.efisiensiBiaya; minM=maxM=r.marginKeuntungan; have = true; }
      else {
        if (r.keuntunganBersih < minU) minU = r.keuntunganBersih;
        if (r.keuntunganBersih > maxU) maxU = r.keuntunganBersih;
        if (r.efisiensiBiaya < minE) minE = r.efisiensiBiaya;
        if (r.efisiensiBiaya > maxE) maxE = r.efisiensiBiaya;
        if (r.marginKeuntungan < minM) minM = r.marginKeuntungan;
        if (r.marginKeuntungan > maxM) maxM = r.marginKeuntungan;
      }
    }
    if (!have) return;
    for (i = 0; i < records.length; i++) {
      r = records[i];
      if (r.status !== 'VALID') continue;
      var sU = normalizeBenefit(r.keuntunganBersih, minU, maxU);
      var sE = normalizeBenefit(r.efisiensiBiaya, minE, maxE);
      var sM = normalizeBenefit(r.marginKeuntungan, minM, maxM);
      r.skorM2 = W.untung * sU + W.eff * sE + W.margin * sM;
    }
  }

  function computeAllScores(records) {
    computeM1Scores(records);
    computeM2Scores(records);
    var validCount = 0;
    for (var i = 0; i < records.length; i++) {
      if (records[i].status === 'VALID') {
        records[i].skorAkhir = W.m1 * records[i].skorM1 + W.m2 * records[i].skorM2;
        validCount++;
      }
    }
    return { validCount: validCount, note: validCount === 0 ? 'Tidak ada record VALID' : ('Skor dihitung untuk ' + validCount + ' record VALID') };
  }

  function isBetterRanking(a, b) {
    var ds = a.skorAkhir - b.skorAkhir;
    if (Math.abs(ds) > EPS) return ds > 0;
    var dm = a.skorM1 - b.skorM1;
    if (Math.abs(dm) > EPS) return dm > 0;
    return a.id < b.id;
  }

  function selectionSortRanking(arr) {
    for (var i = 0; i < arr.length; i++) {
      var best = i;
      for (var j = i + 1; j < arr.length; j++) {
        if (isBetterRanking(arr[j], arr[best])) best = j;
      }
      if (best !== i) {
        var tmp = arr[i]; arr[i] = arr[best]; arr[best] = tmp;
      }
    }
    return arr;
  }

  function buildRanking(records) {
    var info = computeAllScores(records);
    var arr = [];
    for (var i = 0; i < records.length; i++) {
      if (records[i].status === 'VALID') arr.push(cloneCandidate(records[i]));
    }
    selectionSortRanking(arr);
    return { ranking: arr, note: info.note, validCount: info.validCount };
  }

  function format2(x) {
    return (Math.round((x + 1e-12) * 100) / 100).toFixed(2);
  }

  return {
    EPS: EPS, W: W,
    trim: trim, isValidIdChars: isValidIdChars, hasUnsafeNameChars: hasUnsafeNameChars,
    parseNumberField: parseNumberField, parseIntField: parseIntField,
    makeEmpty: makeEmpty, cloneCandidate: cloneCandidate,
    validateAndDerive: validateAndDerive,
    parseCsv: parseCsv,
    normalizeBenefit: normalizeBenefit,
    computeM1Scores: computeM1Scores, computeM2Scores: computeM2Scores, computeAllScores: computeAllScores,
    isBetterRanking: isBetterRanking, selectionSortRanking: selectionSortRanking,
    buildRanking: buildRanking, format2: format2
  };
});
