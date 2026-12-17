(function () {
  'use strict';
  var K = window.K13;
  var records = [];

  function $(id) { return document.getElementById(id); }
  function setStatus(msg) { $('statusLine').textContent = msg; }

  function escapeHtml(s) {
    return String(s).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;');
  }

  function badge(status) {
    var cls = status === 'VALID' ? 'badge-valid' : (status === 'DATA_INCOMPLETE' ? 'badge-incomplete' : 'badge-invalid');
    return '<span class="badge ' + cls + '">' + escapeHtml(status) + '</span>';
  }

  function rowClass(status) {
    if (status === 'INVALID') return 'row-invalid';
    if (status === 'DATA_INCOMPLETE') return 'row-incomplete';
    return '';
  }

  function renderAll() {
    var tbody = $('allTable').querySelector('tbody');
    var html = '';
    for (var i = 0; i < records.length; i++) {
      var c = records[i];
      html += '<tr class="' + rowClass(c.status) + '">' +
        '<td>' + escapeHtml(c.id) + '</td>' +
        '<td>' + escapeHtml(c.namaUsaha) + '</td>' +
        '<td>' + c.jumlahPenjualan + '</td>' +
        '<td>' + c.pertumbuhanPenjualan + '</td>' +
        '<td>' + c.frekuensiTransaksi + '</td>' +
        '<td>' + c.pendapatan + '</td>' +
        '<td>' + c.totalBiaya + '</td>' +
        '<td>' + c.keuntunganBersih + '</td>' +
        '<td>' + K.format2(c.efisiensiBiaya) + '</td>' +
        '<td>' + K.format2(c.marginKeuntungan) + '</td>' +
        '<td>' + badge(c.status) + '</td>' +
        '<td>' + escapeHtml(c.catatanStatus || '-') + '</td>' +
      '</tr>';
    }
    tbody.innerHTML = html;
  }

  function renderRanking() {
    var res = K.buildRanking(records);
    var tbody = $('rankTable').querySelector('tbody');
    var html = '';
    for (var i = 0; i < res.ranking.length; i++) {
      var c = res.ranking[i];
      html += '<tr>' +
        '<td>' + (i + 1) + '</td>' +
        '<td>' + escapeHtml(c.id) + '</td>' +
        '<td>' + escapeHtml(c.namaUsaha) + '</td>' +
        '<td>' + K.format2(c.skorM1) + '</td>' +
        '<td>' + K.format2(c.skorM2) + '</td>' +
        '<td>' + K.format2(c.skorAkhir) + '</td>' +
        '<td>' + badge(c.status) + '</td>' +
      '</tr>';
    }
    if (res.ranking.length === 0) {
      html = '<tr><td colspan="7">Tidak ada record VALID untuk ranking.</td></tr>';
    }
    tbody.innerHTML = html;
    setStatus(res.note + '. Total record: ' + records.length + '.');
    renderAll();
  }

  function loadDataset() {
    try {
      if (typeof window.DATASET_CSV !== 'string' || K.trim(window.DATASET_CSV) === '') {
        setStatus('Dataset tidak termuat (dataset.js tidak ditemukan).');
        $('rankTable').querySelector('tbody').innerHTML = '<tr><td colspan="7">Dataset tidak termuat.</td></tr>';
        return false;
      }
      records = K.parseCsv(window.DATASET_CSV);
      setStatus('Dataset dimuat: ' + records.length + ' record. Klik "Hitung & Ranking" untuk menghitung skor.');
      $('searchResult').textContent = 'Belum ada pencarian.';
      renderAll();
      // kosongkan ranking sampai dihitung
      $('rankTable').querySelector('tbody').innerHTML = '<tr><td colspan="7">Klik "Hitung & Ranking".</td></tr>';
      return true;
    } catch (e) {
      setStatus('Gagal memuat dataset: ' + e.message);
      $('rankTable').querySelector('tbody').innerHTML = '<tr><td colspan="7">Dataset gagal dimuat.</td></tr>';
      return false;
    }
  }

  function search() {
    var q = K.trim($('q').value).toLowerCase();
    if (!q) { $('searchResult').textContent = 'Masukkan ID atau nama.'; return; }
    var found = [];
    for (var i = 0; i < records.length; i++) {
      var c = records[i];
      if (c.id.toLowerCase() === q || c.namaUsaha.toLowerCase().indexOf(q) >= 0) found.push(c);
    }
    if (found.length === 0) { $('searchResult').textContent = 'Data tidak ditemukan.'; return; }
    var html = '<table><thead><tr><th>ID</th><th>Nama</th><th>Status</th><th>Catatan</th></tr></thead><tbody>';
    for (var j = 0; j < found.length; j++) {
      html += '<tr class="' + rowClass(found[j].status) + '"><td>' + escapeHtml(found[j].id) + '</td><td>' + escapeHtml(found[j].namaUsaha) + '</td><td>' + badge(found[j].status) + '</td><td>' + escapeHtml(found[j].catatanStatus || '-') + '</td></tr>';
    }
    html += '</tbody></table>';
    $('searchResult').innerHTML = html;
  }

  function onAdd(e) {
    e.preventDefault();
    var f = e.target;
    var raw = {
      id: f.id.value,
      namaUsaha: f.namaUsaha.value,
      jumlahPenjualan: f.jumlahPenjualan.value,
      pertumbuhanPenjualan: f.pertumbuhanPenjualan.value,
      frekuensiTransaksi: f.frekuensiTransaksi.value,
      pendapatan: f.pendapatan.value,
      totalBiaya: f.totalBiaya.value
    };
    // validasi input mentah seperti menu C++
    if (K.trim(raw.id) === '' || raw.id !== K.trim(raw.id)) { $('formMsg').textContent = 'ID tidak valid (kosong/spasi di tepi).'; return; }
    var c = K.makeEmpty();
    c.id = raw.id;
    c.namaUsaha = K.trim(raw.namaUsaha);
    // cek duplikat
    for (var i = 0; i < records.length; i++) {
      if (records[i].id === c.id) { $('formMsg').textContent = 'ID duplikat: ' + c.id; return; }
    }
    var pj = K.parseNumberField(raw.jumlahPenjualan);
    var pt = K.parseNumberField(raw.pertumbuhanPenjualan);
    var pf = K.parseIntField(raw.frekuensiTransaksi);
    var pp = K.parseNumberField(raw.pendapatan);
    var pb = K.parseNumberField(raw.totalBiaya);
    if (pj.kind !== 'OK' || pt.kind !== 'OK' || pf.kind !== 'OK' || pp.kind !== 'OK' || pb.kind !== 'OK') {
      $('formMsg').textContent = 'Input numerik tidak valid. Aksi dibatalkan.';
      return;
    }
    c.jumlahPenjualan = pj.value;
    c.pertumbuhanPenjualan = pt.value;
    c.frekuensiTransaksi = pf.value;
    c.pendapatan = pp.value;
    c.totalBiaya = pb.value;
    c.dataOrigin = 'MANUAL';
    c.seed = 0;

    var v = K.validateAndDerive(c);
    // tolak ID/nama terlarang sama seperti insertNode C++
    if (K.trim(v.id) === '') { $('formMsg').textContent = 'ID kosong.'; return; }
    if (!K.isValidIdChars(v.id)) { $('formMsg').textContent = 'ID mengandung karakter terlarang (hanya huruf/angka/-/_).'; return; }
    if (K.hasUnsafeNameChars(v.namaUsaha)) { $('formMsg').textContent = 'Nama mengandung koma/kutip/newline.'; return; }
    records.push(v);
    $('formMsg').textContent = 'Record ditambahkan dengan status ' + v.status + (v.catatanStatus ? (' (' + v.catatanStatus + ')') : '') + '.';
    renderRanking();
    f.reset();
  }

  function resetView() {
    records = [];
    $('allTable').querySelector('tbody').innerHTML = '';
    $('rankTable').querySelector('tbody').innerHTML = '';
    $('searchResult').textContent = 'Belum ada pencarian.';
    $('formMsg').textContent = '';
    setStatus('Tampilan direset. Muat dataset untuk mulai.');
  }

  document.addEventListener('DOMContentLoaded', function () {
    $('btnLoad').addEventListener('click', function () { if (loadDataset()) renderRanking(); });
    $('btnRank').addEventListener('click', renderRanking);
    $('btnSearch').addEventListener('click', search);
    $('btnReset').addEventListener('click', resetView);
    $('addForm').addEventListener('submit', onAdd);
    if (loadDataset()) {
      renderRanking();
    }
  });
})();
