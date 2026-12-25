'use strict';
const parado = matchMedia('(prefers-reduced-motion: reduce)').matches;

// ------------------------------------------------- seletor de programas
const progs = [
  ['Menu', 'menu', 'Tecle F1 e tudo aparece: jogos, simuladores e ferramentas.', 'Menu do TEMPLO-64 com a lista de programas'],
  ['Voo', 'voo', 'Decole, estoure 7 balões entre as montanhas e pouse de volta na pista.', 'Avião visto de trás em curva sobre um vale com montanhas'],
  ['Foguete', 'foguete', 'Separe estágios, incline aos poucos e tente chegar à órbita. A Lua também está lá.', 'Foguete subindo inclinado com o planeta abaixo'],
  ['Órbita', 'orbita', 'O mapa mostra sua trajetória. Quando o perigeu passa de 70 km, você está em órbita.', 'Mapa com a órbita do foguete em volta do planeta'],
  ['Labirinto', 'labirinto', 'Ache os cristais, abra a saída e atire nos fantasmas. O mapa muda a cada partida.', 'Corredor de tijolos em primeira pessoa'],
  ['Invasores', 'invasores', 'Eles descem mais rápido a cada onda. Use os escudos enquanto existirem.', 'Fileiras de alienígenas sobre quatro escudos verdes'],
  ['Blocos', 'blocos', 'Encaixe as peças e feche linhas. A sombra mostra onde elas vão cair.', 'Jogo de blocos que caem'],
  ['Tijolos', 'tijolos', 'Rebata a bola com o mouse ou com as setas até derrubar a parede.', 'Parede de tijolos coloridos e uma raquete'],
  ['Paint', 'paint', 'Nove ferramentas e as 16 cores do Commodore 64. Os desenhos ficam salvos no disco.', 'Programa de desenho com um círculo e um quadrado'],
  ['Editor', 'editor', 'Escreva com acentos e ç, copie, cole e salve.', 'Editor com o texto de boas-vindas'],
  ['BASIC', 'basic', 'O terminal é uma linguagem de programação, com comandos de gráfico e som.', 'Espiral colorida desenhada por um programa em BASIC'],
];
const lista = document.getElementById('lista'), foto = document.getElementById('foto'), fala = document.getElementById('fala'), painel = document.getElementById('painel');
let timer = 0;
function escolhe(i, foco) {
  const p = progs[i];
  [...lista.children].forEach((b, j) => { b.setAttribute('aria-selected', j === i); b.tabIndex = j === i ? 0 : -1; if (j === i && foco) b.focus(); });
  painel.setAttribute('aria-labelledby', 't' + i);
  foto.src = 'img/' + p[1] + '.png'; foto.alt = p[3];
  clearInterval(timer);
  if (parado) { fala.textContent = p[2]; return; }
  let n = 0;                                    // texto letra por letra, como nos RPGs
  timer = setInterval(() => { fala.textContent = p[2].slice(0, n += 2); if (n >= p[2].length) clearInterval(timer); }, 28);
}
progs.forEach((p, i) => {
  const b = document.createElement('button');
  b.type = 'button'; b.textContent = p[0]; b.id = 't' + i; b.setAttribute('role', 'tab'); b.setAttribute('aria-controls', 'painel');
  b.onclick = () => escolhe(i);
  b.onkeydown = e => {
    const d = { ArrowDown: 1, ArrowRight: 1, ArrowUp: -1, ArrowLeft: -1 }[e.key];
    if (d) { e.preventDefault(); escolhe((i + d + progs.length) % progs.length, true); }
  };
  lista.append(b);
});
escolhe(0);

// ------------------------------------------------- dados dos arquivos
fetch('download/info.json').then(r => r.json()).then(info => {
  for (const [nome, d] of Object.entries(info)) {
    document.querySelectorAll(`[data-kb="${nome}"]`).forEach(e => e.textContent = `(${Math.round(d.bytes / 1024)} KB)`);
    document.querySelectorAll(`[data-sha="${nome}"]`).forEach(e => e.textContent = d.sha256);
  }
}).catch(() => document.querySelectorAll('details').forEach(d => d.hidden = true));

// ------------------------------------------------- 10 PRINT de verdade
{
  const pre = document.getElementById('c64'), lab = document.getElementById('lab'), cv = document.createElement('canvas'), g = cv.getContext('2d');
  cv.style.cssText = 'display:block;width:100%'; lab.append(cv);
  const cols = 40, rows = 14; cv.width = cols * 8; cv.height = rows * 8; g.strokeStyle = '#a49bf0'; g.lineWidth = 2;
  let n = 0;
  const passo = () => {
    if (n >= cols * rows) { g.drawImage(cv, 0, 8, cols * 8, (rows - 1) * 8, 0, 0, cols * 8, (rows - 1) * 8); g.clearRect(0, (rows - 1) * 8, cols * 8, 8); n -= cols; }
    const x = n % cols * 8, y = (n / cols | 0) * 8, r = Math.random() < .5;
    g.beginPath(); g.moveTo(x, r ? y : y + 8); g.lineTo(x + 8, r ? y + 8 : y); g.stroke(); n++;
  };
  if (parado) for (let i = 0; i < cols * rows; i++) passo();
  else {
    let vis = false; new IntersectionObserver(e => vis = e[0].isIntersecting).observe(pre);
    setInterval(() => { if (vis && !document.hidden) for (let i = 0; i < 4; i++) passo(); }, 50);
  }
}

// ------------------------------------------------- cena de titulo: paralaxe + chao em perspectiva (Mode 7)
{
  const cv = document.getElementById('cena'), g = cv.getContext('2d', { alpha: false });
  let w, h, hz, fundo, chao, img;
  const rgb = s => [1, 3, 5].map(i => parseInt(s.substr(i, 2), 16));
  const ceu = ['#1c1f6b', '#26308c', '#3148aa', '#4166c4', '#5b8bd8', '#86b1e6', '#b9d2ea', '#ecdcc4', '#ffd9a0', '#ffc27a'].map(rgb);
  const ruido = (x, s) => Math.sin(x * .021 + s) * .5 + Math.sin(x * .057 + s * 2.3) * .3 + Math.sin(x * .13 + s * 4.1) * .2;

  function serra(alt, cor, luz, seed, larg) {       // camada de montanhas que se repete
    const c = document.createElement('canvas'); c.width = larg; c.height = 90; const q = c.getContext('2d'), k = Math.PI * 2 / larg, ys = [];
    for (let x = 0; x < larg; x++) { let v = 0; for (const [f, a] of [[2, .45], [5, .3], [11, .16], [23, .09]]) { const t = ((x * k * f / (Math.PI * 2) + seed * f * .37) % 1 + 1) % 1; v += a * (1 - Math.abs(t * 2 - 1)); } ys.push(Math.round(90 - alt * v)); }
    for (let x = 0; x < larg; x++) {
      q.fillStyle = cor; q.fillRect(x, ys[x], 1, 90);
      if (ys[(x + 1) % larg] >= ys[x]) { q.fillStyle = luz; for (let y = ys[x]; y < 90; y++) if (y - ys[x] < 14 || (x + y) % 2 && y - ys[x] < 24) q.fillRect(x, y, 1, 1); }
    }
    return c;
  }
  const longe = serra(74, '#6f86c9', '#93a8de', .2, 512), perto = serra(44, '#3f6a86', '#5c8f98', .7, 640);

  function templo() {                               // fachada em pixel art, luz vindo da direita
    const c = document.createElement('canvas'); c.width = 120; c.height = 74; const q = c.getContext('2d');
    const r = (x, y, a, b, f) => { q.fillStyle = f; q.fillRect(x, y, a, b); };
    for (let i = 0; i < 4; i++) { r(i * 3, 73 - (3 - i) * 0 - i * 3 - 2, 120 - i * 6, 3, i % 2 ? '#e8cfa2' : '#d3b27e'); r(i * 3, 73 - i * 3, 120 - i * 6, 1, '#8a6547'); }
    r(14, 28, 92, 33, '#4a2f55');                   // interior
    r(52, 34, 16, 27, '#ffc83d'); r(54, 36, 12, 25, '#fff0b0'); r(50, 32, 20, 2, '#a8763f');
    for (let i = 0; i < 6; i++) { const x = 14 + i * 16 + (i > 2 ? 2 : 0) - (i < 3 ? 0 : 0); r(x, 28, 10, 33, '#c79c69'); r(x + 3, 28, 6, 33, '#efd9ae'); r(x + 5, 28, 3, 33, '#fff6da'); r(x - 1, 27, 12, 3, '#f7e6c0'); r(x - 1, 59, 12, 3, '#d3b27e'); }
    r(8, 20, 104, 7, '#e8cfa2'); r(8, 20, 104, 1, '#fff6da'); r(8, 26, 104, 1, '#8a6547'); for (let x = 12; x < 110; x += 8) r(x, 22, 4, 3, '#b98a5c');
    for (let y = 0; y < 18; y++) { const a = Math.round(y * 3.1); r(60 - a, 2 + y, a * 2, 1, y < 2 ? '#fff6da' : '#dcbd8a'); r(60 - a, 2 + y, 3, 1, '#a8763f'); r(57 + a, 2 + y, 3, 1, '#fff6da'); }
    q.fillStyle = '#b5472a'; q.beginPath(); q.arc(60, 13, 5, 0, 7); q.fill(); r(58, 11, 4, 4, '#ffc83d');
    return c;
  }
  const tp = templo();
  const nuvem = (x, y, s) => { for (const [a, b, l, f] of [[0, 4, 34, '#e9eefb'], [4, 1, 22, '#fff'], [9, -2, 11, '#fff'], [2, 7, 30, '#b9c9ec']]) { g.fillStyle = f; g.fillRect(x + a * s | 0, y + b * s | 0, l * s | 0, Math.ceil(3 * s)); } };
  const aviao = ['......r.........', '.....rr.....w...', 'r..wwwwwwwww....', 'rrwwbbwwwwwwwo..', '..wwwwwwwwww....', '.....rrrr.......'], corA = { r: '#d8402a', w: '#fff', b: '#3148aa', o: '#ffc83d' };

  function mede() {
    const r = cv.getBoundingClientRect(), e = Math.max(2, Math.round(r.height / 240));
    w = cv.width = Math.ceil(r.width / e); h = cv.height = Math.ceil(r.height / e); hz = Math.round(h * .6);
    fundo = document.createElement('canvas'); fundo.width = w; fundo.height = hz; const q = fundo.getContext('2d'), d = q.createImageData(w, hz);
    for (let y = 0; y < hz; y++) for (let x = 0; x < w; x++) {   // degrade com pontilhado entre as faixas
      const f = y / hz * (ceu.length - 1), i = f | 0, fr = f - i, lim = [[.2, .7], [.95, .45]][y & 1][x & 1], c = ceu[Math.min(ceu.length - 1, i + (fr > lim ? 1 : 0))], o = (y * w + x) * 4;
      d.data[o] = c[0]; d.data[o + 1] = c[1]; d.data[o + 2] = c[2]; d.data[o + 3] = 255;
    }
    q.putImageData(d, 0, 0); q.fillStyle = '#fff';
    for (let i = 0; i < w * hz / 900; i++) q.fillRect(Math.random() * w | 0, Math.random() ** 2 * hz * .4 | 0, 1, 1);
    chao = h - hz; img = g.createImageData(w, chao);
  }
  const V1 = rgb('#4f9a3c'), V2 = rgb('#62b347'), P1 = rgb('#e3c78f'), P2 = rgb('#cda96d'), PB = rgb('#8a6547'), BR = rgb('#c4d9a8');

  function desenha(t) {
    g.drawImage(fundo, 0, 0);
    const cx = w / 2 | 0;
    for (let i = 0; i < 5; i++) { const s = 1 + (i % 3) * .5, l = w + 80; nuvem(((i * 97 + t * (3 + i % 3 * 2)) % l) - 60, hz * (.2 + (i * 37 % 40) / 100), s); }
    for (const [m, v] of [[longe, 2], [perto, 6]]) { const o = (t * v | 0) % m.width; for (let x = -o; x < w; x += m.width) g.drawImage(m, x, hz - 88); }
    const ax = (t * 34 % (w + 260)) - 40 | 0, ay = hz * .52 + Math.sin(t * 1.3) * 5 | 0;
    aviao.forEach((l, j) => [...l].forEach((c, i) => { if (corA[c]) { g.fillStyle = corA[c]; g.fillRect(ax + i * 2, ay + j * 2, 2, 2); } }));
    const d = img.data;                             // chao: cada linha tem sua propria escala
    for (let y = 0; y < chao; y++) {
      const z = 900 / (y + 5), v = z + t * 14, n = Math.min(1, 14 / (y + 4) * .55), faixa = (Math.floor(v / 14) & 1);
      let o = y * w * 4;
      for (let x = 0; x < w; x++, o += 4) {
        const u = (x - cx) * z / 62, au = Math.abs(u); let c;
        if (au < 13) c = au > 11.6 ? PB : ((Math.floor((u + 100) / 6 + (faixa ? .5 : 0)) + faixa) & 1) ? P1 : P2;
        else c = ((Math.floor(u / 14 + 1000)) + faixa) & 1 ? V1 : V2;
        d[o] = c[0] + (BR[0] - c[0]) * n; d[o + 1] = c[1] + (BR[1] - c[1]) * n; d[o + 2] = c[2] + (BR[2] - c[2]) * n; d[o + 3] = 255;
      }
    }
    g.putImageData(img, 0, hz);
    g.drawImage(tp, cx - 60, hz - 68);
  }
  mede(); let tl = 0, visivel = true;
  new ResizeObserver(() => { mede(); desenha(tl); }).observe(cv);
  new IntersectionObserver(e => visivel = e[0].isIntersecting).observe(cv);
  let ult = 0;
  const laco = ms => { requestAnimationFrame(laco); if (!visivel || ms - ult < 33) return; ult = ms; tl = ms / 1000; desenha(tl); };
  desenha(4); if (!parado) requestAnimationFrame(laco);
}
