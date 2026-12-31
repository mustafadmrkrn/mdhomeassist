/* MD Schools Duba: NETA Duba panelinin Firebase'den okuyan kopyası.
   Orijinal site: https://mustafadmrkrn.github.io/bioglowduba/ (değişmeden çalışır). */
(function () {
  const FB = "https://bioglowduba-default-rtdb.europe-west1.firebasedatabase.app";
  const $ = id => document.getElementById(id);
  const pad = n => String(n).padStart(2, "0");
  const fx = (v, n = 1) => v == null || isNaN(v) ? "--" : Number(v).toFixed(n);
  const DSM = {1: "Hat LOW: 4.7k direnç yok ya da DATA, GND'ye kısa", 2: "Cihaz bulunamadı: 3 kabloyu kontrol et", 3: "Okuma hatası (CRC): kablo/gürültü", 4: "Ölçüm başlatılıyor…"};
  const S = [
    {k: "t",  ad: "Hava sıcaklığı",  br: "°C",  renk: "#f97316", rp: "#dc2626"},
    {k: "sw", ad: "Su sıcaklığı",    br: "°C",  renk: "#0891b2", rp: "#0891b2"},
    {k: "h",  ad: "Bağıl nem",       br: "%",   renk: "#3b82f6", rp: "#2563eb"},
    {k: "p",  ad: "Hava basıncı",    br: "hPa", renk: "#8b5cf6", rp: "#7c3aed"},
    {k: "tb", ad: "Su berraklığı",   br: "%",   renk: "#16a34a", rp: "#059669"},
    {k: "w",  ad: "Titreşim indeksi", br: "",   renk: "#d97706", rp: "#d97706"},
    {k: "d",  ad: "Su seviyesi (mesafe)", br: "cm", renk: "#0d9488", rp: "#0d9488"}
  ];
  const dir = a => a < 0 || isNaN(a) ? "Bağlı değil" : ["Kuzey", "Kuzeydoğu", "Doğu", "Güneydoğu", "Güney", "Güneybatı", "Batı", "Kuzeybatı"][Math.floor(a / 45 + .5) % 8];
  const tar = e => { const d = new Date(e * 1000); return pad(d.getDate()) + "." + pad(d.getMonth() + 1) + "." + d.getFullYear() + " " + pad(d.getHours()) + ":" + pad(d.getMinutes()); };
  const gun = e => { const d = new Date(e * 1000); return d.getFullYear() + "-" + pad(d.getMonth() + 1) + "-" + pad(d.getDate()); };

  /* ---------- iskelet ---------- */
  $("dubaGorunum").innerHTML =
    '<div class="dz-uyari" id="dzUyari"></div>' +
    '<div class="dz-ust"><h2>NETA DUBA · OTONOM DENİZ ÜSTÜ GÖZLEM İSTASYONU</h2>' +
    '<div class="dz-pil"><span id="dzLink">Bağlanıyor…</span><span>Wi-Fi <b id="dzRssi">--</b> dBm</span><span>GPS <b id="dzGps">--</b></span><span>Çalışma <b id="dzUp">--</b></span></div></div>' +
    '<div class="dz-izgara">' +
      '<div class="kart dz-k"><div class="etiket">Duba yönü</div><svg class="dz-pus" viewBox="-30 -30 60 60"><circle r="27" fill="none" stroke="var(--line)" stroke-width="1.5"/><text y="-17" font-size="7" text-anchor="middle" fill="var(--accent)">K</text><g id="dzIbre"><polygon points="0,-20 4,0 -4,0" fill="var(--accent)"/><polygon points="0,20 4,0 -4,0" fill="var(--mut)" opacity=".6"/></g></svg><div class="buyuk" id="dzYon" style="font-size:30px;margin-top:10px">--</div><div class="alt">Açı: <b id="dzAci">--</b>°</div></div>' +
      '<div class="kart dz-k"><div class="etiket">Hava sıcaklığı</div><div class="buyuk"><span id="dzT">--</span><small>°C</small></div><div class="alt" id="dzTa"></div></div>' +
      '<div class="kart dz-k"><div class="etiket">Bağıl nem</div><div class="buyuk"><span id="dzH">--</span><small>%</small></div><div class="cubuk"><i id="dzHb" style="width:0;background:#3b82f6"></i></div></div>' +
      '<div class="kart dz-k"><div class="etiket">Hava basıncı</div><div class="buyuk"><span id="dzP">--</span><small>hPa</small></div><div class="alt">BMP180</div></div>' +
      '<div class="kart dz-k"><div class="etiket">Su berraklığı</div><div class="buyuk"><span id="dzTb">--</span><small>%</small></div><div class="cubuk"><i id="dzTbb" style="width:0;background:#16a34a"></i></div><div class="alt" id="dzTbt"></div></div>' +
      '<div class="kart dz-k"><div class="etiket">Su seviyesi</div><div class="buyuk"><span id="dzD">--</span><small>cm</small></div><div class="alt">Dalga yüksekliği: <b id="dzDw">--</b> cm</div></div>' +
      '<div class="kart dz-k"><div class="etiket">Su sıcaklığı</div><div class="buyuk"><span id="dzSw">--</span><small>°C</small></div><div class="alt" id="dzSwa"></div></div>' +
      '<div class="kart dz-k"><div class="etiket">Deniz durumu</div><div class="buyuk" id="dzDeniz" style="font-size:24px;margin-top:10px">--</div><div class="alt"><b id="dzW">--</b> titreşim indeksi</div><div class="dz-deniz"><svg viewBox="0 0 200 34" preserveAspectRatio="none"><path id="dzDalga" d="" fill="#0ea5e9" opacity=".75"/></svg></div></div>' +
    '</div>' +
    '<div class="kart dz-konum"><div><div class="etiket">Konum</div><b id="dzKonum">--</b><div class="knot" id="dzKonumN"></div></div><a class="dz-btn" id="dzHarita" target="_blank" rel="noopener">Haritada aç ↗</a></div>' +
    '<section class="kart olcum"><div class="ust"><div><div class="etiket">Geçmiş grafikler</div><div class="knot" id="dzDurum">Yükleniyor…</div></div>' +
    '<div><button class="dz-btn on" id="dzRapor">✉ Veri raporu al</button></div></div>' +
    '<div class="dz-chip" id="dzSeri"></div><div class="sekmeler" id="dzAralik"><button data-a="1" class="aktif">24 Saat</button><button data-a="7">7 Gün</button><button data-a="30">30 Gün</button></div>' +
    '<div class="kutu"><canvas id="gDuba"></canvas><div class="bos" id="dzBos">Bu aralıkta henüz kayıt yok</div></div>' +
    '<div class="dz-ozet" id="dzOzet"></div></section>';

  $("dzSeri").innerHTML = S.map((s, i) => '<button data-k="' + s.k + '"' + (i === 0 ? ' class="aktif"' : "") + ">" + s.ad + "</button>").join("");

  /* ---------- anlık veri ---------- */
  let zamanlayici = null, aktif = false;
  function dalgaYolu(a, ph) { let y = "M0 34"; for (let x = 0; x <= 200; x += 5) y += " L" + x + " " + (17 + a * Math.sin(x / 14 + ph)).toFixed(1); return y + " L200 34 Z"; }
  async function son() {
    const uy = $("dzUyari");
    try {
      const r = await fetch(FB + "/duba/son.json", {cache: "no-store"}); const d = await r.json();
      if (!d) throw 0;
      const yas = d.epoch > 100000 ? Date.now() / 1000 - d.epoch : null, ok = yas != null && yas < 45;
      $("dzLink").textContent = ok ? "● Canlı" : "○ Duba çevrimdışı"; $("dzLink").style.color = ok ? "#16a34a" : "#dc2626";
      uy.style.display = ok ? "none" : "block";
      uy.textContent = yas == null ? "Cihazın saati henüz ayarlanmadı." : "Son veri " + (yas < 3600 ? Math.round(yas / 60) + " dakika" : Math.round(yas / 3600) + " saat") + " önce geldi. Duba kapalı ya da internetsiz olabilir.";
      $("dzRssi").textContent = d.rssi;
      const g = $("dzGps");
      if (d.gps) { g.textContent = d.sat + " uydu · Fix"; g.style.color = "#16a34a"; }
      else if (d.gpsd) { g.textContent = "Aranıyor…"; g.style.color = "#f59e0b"; }
      else { g.textContent = "Bağlı değil"; g.style.color = "#dc2626"; }
      const s = d.up, u = Math.floor(s / 3600) + " sa " + Math.floor(s % 3600 / 60) + " dk"; $("dzUp").textContent = u;
      if (d.comp >= 0) { $("dzYon").textContent = dir(d.comp); $("dzAci").textContent = d.comp; $("dzIbre").setAttribute("transform", "rotate(" + d.comp + ")"); }
      else { $("dzYon").textContent = "Bağlı değil"; $("dzAci").textContent = "--"; }
      $("dzT").textContent = fx(d.t); $("dzTa").textContent = "Alarm eşiği: " + fx(d.esik, 0) + " °C" + (d.alarm ? " · ALARM" : "");
      $("dzH").textContent = fx(d.h); $("dzHb").style.width = (d.h || 0) + "%";
      $("dzP").textContent = d.p == null ? "Yok" : fx(d.p);
      $("dzTb").textContent = fx(d.tb, 0); $("dzTbb").style.width = (d.tb || 0) + "%";
      $("dzTbt").textContent = d.tb > 70 ? "Berrak" : d.tb > 35 ? "Orta bulanıklık" : "Yüksek bulanıklık";
      $("dzD").textContent = d.d == null ? "Yok" : fx(d.d); $("dzDw").textContent = d.d == null ? "--" : fx(d.dw);
      $("dzSw").textContent = d.sw == null ? "Yok" : fx(d.sw);
      $("dzSwa").textContent = d.sw == null ? (DSM[d.dsd] || "Sensör okunamıyor") : (d.t == null ? "" : "Havadan farkı: " + ((d.t - d.sw) >= 0 ? "+" : "") + fx(d.t - d.sw) + " °C");
      const w = d.w; let st = "Sensör yok", a = 2;
      if (w != null) { st = w >= 20 ? "Şiddetli / Fırtına" : w > 0 ? "Hafif dalgalı" : "Durgun / Sakin"; a = w >= 20 ? 12 : w > 0 ? 6 : 2; }
      $("dzDeniz").textContent = st; $("dzW").textContent = fx(w); $("dzDalga").setAttribute("d", dalgaYolu(a, 0));
      $("dzKonum").textContent = fx(d.lat, 5) + "° K, " + fx(d.lon, 5) + "° D";
      $("dzKonumN").textContent = d.gps ? "GPS konumu" : "GPS sabitlenmedi, varsayılan konum gösteriliyor";
      $("dzHarita").href = "https://www.openstreetmap.org/?mlat=" + d.lat + "&mlon=" + d.lon + "#map=14/" + d.lat + "/" + d.lon;
    } catch (e) { console.error(e); uy.style.display = "block"; uy.textContent = "Duba verisine ulaşılamadı. Sayfayı yenile ya da biraz sonra tekrar dene."; }
  }

  /* ---------- geçmiş grafik ---------- */
  let seri = "t", aralik = 1, veriYol = "olcumler", kayit = [];
  async function getirAralik(a, b) {
    const yol = (b - a) / 86400 <= 2.01 ? "olcumler" : "saatlik";
    const r = await fetch(FB + "/duba/" + yol + ".json?orderBy=%22$key%22&startAt=%22" + a + "%22&endAt=%22" + b + "%22", {cache: "no-store"});
    const o = await r.json();
    return {yol, veri: o ? Object.values(o).filter(x => x && x.epoch).sort((x, y) => x.epoch - y.epoch) : []};
  }
  async function gecmis() {
    const now = Math.floor(Date.now() / 1000);
    try { const g = await getirAralik(now - aralik * 86400, now); kayit = g.veri; veriYol = g.yol; } catch (e) { kayit = []; }
    ciz();
  }
  function ciz() {
    const s = S.filter(x => x.k === seri)[0], n = kayit.filter(x => x[seri] != null), saatlik = veriYol === "saatlik";
    $("dzBos").style.display = n.length ? "none" : "flex";
    $("dzDurum").textContent = n.length ? n.length + (saatlik ? " saatlik özet" : " dakikalık ölçüm") + " · " + tar(n[0].epoch) + " → " + tar(n[n.length - 1].epoch)
      : (saatlik ? "Saatlik özetler cihaz güncellenince biriksin; ilk özet en geç 1 saat içinde gelir." : "Bu aralıkta ölçüm yok.");
    const nokta = k => n.map(x => ({x: x.epoch * 1000, y: x[k]}));
    const ds = [{data: nokta(seri), borderColor: s.renk, backgroundColor: s.renk, borderWidth: 2.4, pointRadius: n.length < 40 ? 3 : 0, tension: .3, order: 1}];
    if (saatlik && n.some(x => x[seri + "_min"] != null)) {
      ds.unshift({data: n.map(x => ({x: x.epoch * 1000, y: x[seri + "_max"]})), borderWidth: 0, pointRadius: 0, backgroundColor: s.renk + "33", fill: "+1", tension: .3, order: 2});
      ds.splice(1, 0, {data: n.map(x => ({x: x.epoch * 1000, y: x[seri + "_min"]})), borderWidth: 0, pointRadius: 0, tension: .3, order: 2});
    }
    const ana = ds[ds.length - 1];
    const veri = {datasets: ds};
    const bas = Date.now() - aralik * 864e5;
    const opt = {responsive: true, maintainAspectRatio: false, animation: false, interaction: {mode: "nearest", axis: "x", intersect: false},
      plugins: {legend: {display: false}, tooltip: {filter: i => i.datasetIndex === ds.length - 1, callbacks: {title: i => fTam.format(new Date(i[0].parsed.x)), label: i => " " + i.parsed.y.toFixed(1) + " " + s.br}}},
      scales: {x: {type: "linear", min: bas, max: Date.now(), ticks: {maxTicksLimit: 6, maxRotation: 0, callback: v => aralik <= 1 ? fSaat.format(new Date(v)) : fKisa.format(new Date(v))}}, y: {grace: "10%", ticks: {}}}};
    boya(opt);
    if (grafikler.gDuba) { grafikler.gDuba.data = veri; grafikler.gDuba.options = opt; boya(opt, grafikler.gDuba); grafikler.gDuba.update(); }
    else { grafikler.gDuba = new Chart($("gDuba"), {type: "line", data: veri, options: opt}); boya(opt, grafikler.gDuba); grafikler.gDuba.update("none"); }
    if (n.length) {
      const v = n.map(x => x[seri]); let top = 0, mn = 1e9, mx = -1e9; v.forEach(y => { top += y; mn = Math.min(mn, y); mx = Math.max(mx, y); });
      $("dzOzet").innerHTML = "<span>En düşük <b>" + mn.toFixed(1) + "</b></span><span>Ortalama <b>" + (top / v.length).toFixed(1) + "</b></span><span>En yüksek <b>" + mx.toFixed(1) + "</b></span><span>" + s.br + "</span>";
    } else $("dzOzet").innerHTML = "";
  }
  $("dzSeri").onclick = e => { const b = e.target.closest("button"); if (!b) return; seri = b.dataset.k; document.querySelectorAll("#dzSeri button").forEach(x => x.classList.toggle("aktif", x === b)); ciz(); };
  $("dzAralik").onclick = e => { const b = e.target.closest("button"); if (!b) return; aralik = +b.dataset.a; document.querySelectorAll("#dzAralik button").forEach(x => x.classList.toggle("aktif", x === b)); gecmis(); };

  /* ---------- rapor balonu ---------- */
  const m = document.createElement("div"); m.className = "dz-modal"; m.id = "dzModal";
  m.innerHTML = '<div class="kart dz-kutu" role="dialog" aria-label="Veri raporu"><h3>Veri raporu al</h3><div class="knot">Seçtiğin veriler ve zaman aralığı için PDF rapor hazırlanır; araştırmanda kullanabilirsin.</div>' +
    '<div class="e">Hangi veriler?</div><div class="dz-chk" id="dzChk">' + S.map(s => '<label><input type="checkbox" value="' + s.k + '" checked> ' + s.ad + "</label>").join("") + "</div>" +
    '<div class="e">Zaman aralığı</div><div class="dz-chip" id="dzSeg"><button data-a="1">Son 24 saat</button><button data-a="7" class="aktif">Son 7 gün</button><button data-a="30">Son 30 gün</button><button data-a="x">Tarih seç</button></div>' +
    '<div class="dz-tarih" id="dzTarih"><input type="date" id="dzD1"><input type="date" id="dzD2"></div>' +
    '<div class="e">E-posta (isteğe bağlı)</div><input type="email" id="dzMail" placeholder="ornek@mail.com">' +
    '<div class="dz-act"><button class="dz-btn on" id="dzPdf">PDF raporu oluştur</button><button class="dz-btn" id="dzTaslak">E-posta taslağı</button><button class="dz-btn" id="dzCsv">CSV</button></div>' +
    '<div class="dz-msg" id="dzMsg"></div><div class="dz-not">PDF: açılan raporda yazdır penceresinde “PDF olarak kaydet”i seç. E-posta taslağı özeti mail uygulamanda açar; PDF dosyasını sen eklersin.</div>' +
    '<div class="dz-act"><button class="dz-btn" id="dzKapat">Kapat</button></div></div>';
  document.body.appendChild(m);
  let raralik = "7";
  const bugun = Date.now() / 1000; $("dzD2").value = gun(bugun); $("dzD1").value = gun(bugun - 7 * 86400);
  $("dzSeg").onclick = e => { const b = e.target.closest("button"); if (!b) return; document.querySelectorAll("#dzSeg button").forEach(x => x.classList.toggle("aktif", x === b)); raralik = b.dataset.a; $("dzTarih").classList.toggle("on", raralik === "x"); };
  $("dzRapor").onclick = () => { $("dzMsg").textContent = ""; m.classList.add("on"); };
  const kapat = () => m.classList.remove("on");
  $("dzKapat").onclick = kapat; m.addEventListener("click", e => { if (e.target === m) kapat(); });
  const secili = () => [...document.querySelectorAll("#dzChk input:checked")].map(i => i.value);
  function sinir() {
    const now = Math.floor(Date.now() / 1000);
    if (raralik === "x") { const a = Math.floor(new Date($("dzD1").value + "T00:00:00") / 1000), b = Math.floor(new Date($("dzD2").value + "T23:59:59") / 1000); return a && b && b > a ? [a, Math.min(b, now)] : null; }
    return [now - Number(raralik) * 86400, now];
  }
  async function hazirla() {
    const keys = secili(), sn = sinir(), msg = $("dzMsg");
    if (!keys.length) { msg.textContent = "En az bir veri seç."; return null; }
    if (!sn) { msg.textContent = "Tarih aralığını kontrol et."; return null; }
    msg.textContent = "Veri alınıyor…";
    let g; try { g = await getirAralik(sn[0], sn[1]); } catch (e) { msg.textContent = "Veri alınamadı. İnternetini kontrol et."; return null; }
    if (!g.veri.length) { msg.textContent = "Bu aralıkta kayıt yok. (Saatlik özetler yeni başladı; 7/30 gün için biraz bekle.)"; return null; }
    msg.textContent = g.veri.length + " kayıt bulundu.";
    return {keys, sn, yol: g.yol, veri: g.veri};
  }
  function ozet(d) {
    return d.keys.map(k => {
      const s = S.filter(x => x.k === k)[0], v = d.veri.filter(x => x[k] != null).map(x => x[k]);
      if (!v.length) return {s, n: 0};
      let top = 0, mn = 1e9, mx = -1e9; v.forEach(y => { top += y; mn = Math.min(mn, y); mx = Math.max(mx, y); });
      if (d.yol === "saatlik") d.veri.forEach(x => { if (x[k + "_min"] != null) { mn = Math.min(mn, x[k + "_min"]); mx = Math.max(mx, x[k + "_max"]); } });
      return {s, n: v.length, mn, mx, ort: top / v.length};
    });
  }
  function svgG(d, s) {
    const n = d.veri.filter(x => x[s.k] != null); if (n.length < 2) return "<p class='yok'>Yeterli veri yok.</p>";
    const vals = n.map(x => x[s.k]), mn = Math.min(...vals), mx = Math.max(...vals), r = (mx - mn) || 1, t0 = n[0].epoch, t1 = n[n.length - 1].epoch, dt = (t1 - t0) || 1;
    const kop = d.yol === "saatlik" ? 10800 : 600, W = 640, H = 150, PL = 44, seg = [[]];
    n.forEach((x, i) => { if (i && x.epoch - n[i - 1].epoch > kop) seg.push([]); seg[seg.length - 1].push(x); });
    const X = e => (PL + (e - t0) / dt * (W - PL - 8)).toFixed(1), Y = v => (H - 18 - (v - mn) / r * (H - 34)).toFixed(1);
    let o = '<svg viewBox="0 0 ' + W + " " + H + '" xmlns="http://www.w3.org/2000/svg"><line x1="' + PL + '" y1="16" x2="' + W + '" y2="16" stroke="#ddd"/><line x1="' + PL + '" y1="' + (H - 18) + '" x2="' + W + '" y2="' + (H - 18) + '" stroke="#ddd"/>' +
      '<text x="' + (PL - 4) + '" y="20" font-size="10" text-anchor="end" fill="#555">' + mx.toFixed(1) + '</text><text x="' + (PL - 4) + '" y="' + (H - 15) + '" font-size="10" text-anchor="end" fill="#555">' + mn.toFixed(1) + '</text>' +
      '<text x="' + PL + '" y="' + (H - 3) + '" font-size="10" fill="#555">' + tar(t0) + '</text><text x="' + W + '" y="' + (H - 3) + '" font-size="10" text-anchor="end" fill="#555">' + tar(t1) + "</text>";
    seg.forEach(sg => { o += sg.length === 1 ? '<circle cx="' + X(sg[0].epoch) + '" cy="' + Y(sg[0][s.k]) + '" r="1.8" fill="' + s.rp + '"/>' : '<polyline fill="none" stroke="' + s.rp + '" stroke-width="1.3" points="' + sg.map(x => X(x.epoch) + "," + Y(x[s.k])).join(" ") + '"/>'; });
    return o + "</svg>";
  }
  function raporHtml(d) {
    const oz = ozet(d), son = d.veri[d.veri.length - 1];
    const konum = son.gps && son.lat ? son.lat.toFixed(5) + "° K, " + son.lon.toFixed(5) + "° D (GPS)" : "GPS sabitlenmemiş; varsayılan konum (yaklaşık)";
    let tablo = "<table><tr><th>Ölçüm</th><th>Kayıt</th><th>En düşük</th><th>Ortalama</th><th>En yüksek</th><th>Birim</th></tr>";
    oz.forEach(x => { tablo += x.n ? "<tr><td>" + x.s.ad + "</td><td>" + x.n + "</td><td>" + x.mn.toFixed(2) + "</td><td>" + x.ort.toFixed(2) + "</td><td>" + x.mx.toFixed(2) + "</td><td>" + x.s.br + "</td></tr>" : "<tr><td>" + x.s.ad + "</td><td colspan='5'>Bu aralıkta veri yok</td></tr>"; });
    tablo += "</table>";
    const gr = d.keys.map(k => { const s = S.filter(x => x.k === k)[0]; return '<div class="g"><h3>' + s.ad + (s.br ? " (" + s.br + ")" : "") + "</h3>" + svgG(d, s) + "</div>"; }).join("");
    return '<!DOCTYPE html><html lang="tr"><head><meta charset="UTF-8"><title>NETA Duba Veri Raporu</title><style>@page{size:A4;margin:14mm}body{font-family:Helvetica,Arial,sans-serif;color:#111;font-size:12px;line-height:1.45;margin:0;padding:16px}h1{font-size:20px;margin:0 0 2px}h2{font-size:14px;margin:18px 0 6px;border-bottom:1px solid #ccc;padding-bottom:3px}h3{font-size:12px;margin:0 0 2px}.m{color:#555}table{border-collapse:collapse;width:100%}th,td{border:1px solid #ccc;padding:4px 6px;text-align:left}th{background:#f1f5f9}.g{margin:8px 0;page-break-inside:avoid}svg{width:100%;height:auto}.yok{color:#888}.u{background:#fff8e1;border:1px solid #f5d77a;padding:8px 10px;border-radius:6px;margin-top:14px}.pb{position:fixed;top:8px;right:8px}@media print{.pb{display:none}}</style></head><body>' +
      '<button class="pb" onclick="window.print()">Yazdır / PDF kaydet</button><h1>MD Schools Duba · Veri Raporu</h1><div class="m">NETA Duba, otonom deniz üstü gözlem istasyonu</div>' +
      "<h2>Rapor bilgileri</h2><div>Dönem: <b>" + tar(d.sn[0]) + " – " + tar(d.sn[1]) + "</b><br>Veri türü: " + (d.yol === "saatlik" ? "saatlik ortalamalar (min–maks bandı ile)" : "dakikalık ölçümler") + "<br>Konum: " + konum + "<br>Rapor oluşturma: " + tar(Date.now() / 1000) + "<br>Kaynak: " + esc(location.origin + location.pathname + "#duba") + "</div>" +
      "<h2>Özet</h2>" + tablo + "<h2>Grafikler</h2>" + gr +
      '<div class="u"><b>Kullanım notu:</b> Veriler düşük maliyetli sensörlerle (DHT21, BMP180, DS18B20, AJ-SR04M, bulanıklık sensörü) toplanmıştır. Sensörler laboratuvarda kalibre edilmemiştir; mutlak ölçüm yerine eğilim ve karşılaştırma için uygundur. Titreşim indeksi cm cinsinden dalga yüksekliği değildir. Kesintisiz kayıt garantisi yoktur; boşluklar cihazın çevrimdışı olduğu zamanlardır. Yayında kaynak olarak “MD Schools NETA Duba, ' + new Date().getFullYear() + '” belirtiniz.</div><script>setTimeout(function(){window.print()},700)<\/script></body></html>';
  }
  $("dzPdf").onclick = async () => { const d = await hazirla(); if (!d) return; const w = window.open("", "_blank"); if (!w) { $("dzMsg").textContent = "Açılır pencere engellendi; bu site için izin ver."; return; } w.document.open(); w.document.write(raporHtml(d)); w.document.close(); };
  $("dzCsv").onclick = async () => {
    const d = await hazirla(); if (!d) return; const ek = d.yol === "saatlik", kol = ["epoch", "zaman"];
    d.keys.forEach(k => { kol.push(k); if (ek) { kol.push(k + "_min"); kol.push(k + "_max"); } });
    const sat = d.veri.map(x => kol.map(c => c === "zaman" ? new Date(x.epoch * 1000).toISOString() : (x[c] == null ? "" : x[c])).join(","));
    const a = document.createElement("a"); a.href = URL.createObjectURL(new Blob([kol.join(",") + "\n" + sat.join("\n")], {type: "text/csv"})); a.download = "neta_duba_" + gun(d.sn[0]) + "_" + gun(d.sn[1]) + ".csv"; a.click();
  };
  $("dzTaslak").onclick = async () => {
    const d = await hazirla(); if (!d) return;
    const satirlar = ozet(d).map(x => x.n ? "- " + x.s.ad + ": en düşük " + x.mn.toFixed(1) + ", ortalama " + x.ort.toFixed(1) + ", en yüksek " + x.mx.toFixed(1) + " " + x.s.br : "- " + x.s.ad + ": veri yok");
    const govde = "MD Schools Duba veri özeti\nDönem: " + tar(d.sn[0]) + " – " + tar(d.sn[1]) + "\n\n" + satirlar.join("\n") + "\n\nCanlı panel: " + location.origin + location.pathname + "#duba\n\n(PDF raporunu panelden oluşturup bu mesaja ekleyebilirsiniz.)\nNot: Sensörler kalibre edilmemiş düşük maliyetli sensörlerdir.";
    location.href = "mailto:" + encodeURIComponent($("dzMail").value.trim()).replace("%40", "@") + "?subject=" + encodeURIComponent("MD Schools Duba veri raporu") + "&body=" + encodeURIComponent(govde);
  };

  /* ---------- sekme yaşam döngüsü ---------- */
  window.dubaAc = function () { aktif = true; son(); gecmis(); clearInterval(zamanlayici); let t = 0; zamanlayici = setInterval(() => { son(); if (++t % 12 === 0) gecmis(); }, 5000); };
  window.dubaKapat = function () { aktif = false; clearInterval(zamanlayici); };
  if (location.hash === "#duba") document.querySelector('#ana button[data-v="duba"]').click();
})();
