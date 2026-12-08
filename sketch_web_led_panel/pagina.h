#pragma once
// Página do painel (servida em GET /). Fica na flash (PROGMEM), não na RAM.
// Slider -> POST /led?duty=N  ·  polling de GET /state a cada 500 ms.

const char PAGINA_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="pt-BR">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Painel de LED</title>
<style>
  :root { --bg:#0f172a; --card:#1e293b; --txt:#e2e8f0; --sub:#94a3b8; --led:#facc15; --web:#38bdf8; --pot:#f97316; }
  * { box-sizing: border-box; }
  body { margin:0; min-height:100vh; display:flex; align-items:center; justify-content:center;
         background:var(--bg); color:var(--txt); font-family:system-ui, sans-serif; }
  .card { background:var(--card); padding:28px 24px; border-radius:16px; width:min(92vw, 380px);
          box-shadow:0 10px 30px #0006; text-align:center; }
  h1 { font-size:1.25rem; margin:0 0 4px; }
  .sub { color:var(--sub); font-size:.85rem; margin-bottom:20px; }
  .lamp { width:96px; height:96px; margin:0 auto 18px; border-radius:50%;
          background:var(--led); transition:opacity .15s, box-shadow .15s; }
  .valor { font-size:2.6rem; font-weight:700; }
  input[type=range] { width:100%; margin:18px 0 10px; accent-color:var(--led); }
  .modo { display:inline-block; padding:4px 12px; border-radius:999px; font-size:.85rem; font-weight:600; }
  .modo.remoto { background:#0c4a6e; color:var(--web); }
  .modo.manual { background:#7c2d12; color:var(--pot); }
  .info { margin-top:16px; color:var(--sub); font-size:.8rem; line-height:1.5; }
  .erro { color:#f87171; }
</style>
</head>
<body>
<main class="card">
  <h1>💡 Painel de LED</h1>
  <div class="sub">ESP32 · PWM com correção gama</div>
  <div class="lamp" id="lamp"></div>
  <div class="valor"><span id="valor">--</span>%</div>
  <input type="range" id="slider" min="0" max="100" value="0" aria-label="Brilho do LED">
  <div><span class="modo" id="modo">--</span></div>
  <div class="info" id="info">conectando...</div>
</main>
<script>
const $ = id => document.getElementById(id);
let arrastando = false, envio = null, ultimoEnviado = -1;

function desenha(s) {
  if (s.mode === 'manual') ultimoEnviado = -1;  // pot assumiu: o próximo envio vale mesmo se repetir
  if (!arrastando) $('slider').value = s.duty;
  $('valor').textContent = arrastando ? $('slider').value : s.duty;
  const b = (arrastando ? $('slider').value : s.duty) / 100;
  $('lamp').style.opacity = 0.12 + 0.88 * b;
  $('lamp').style.boxShadow = '0 0 ' + Math.round(60 * b) + 'px var(--led)';
  $('modo').textContent = s.mode === 'remoto' ? '🌐 remoto (web)' : '🎛️ manual (potenciômetro)';
  $('modo').className = 'modo ' + s.mode;
  $('info').classList.remove('erro');
  $('info').textContent = 'pot: ' + s.pot + '% · PWM: ' + s.pwm + '/1023';
}

async function estado() {
  try {
    const r = await fetch('/state', { cache: 'no-store' });
    desenha(await r.json());
  } catch (e) {
    $('info').textContent = 'sem resposta do ESP32';
    $('info').classList.add('erro');
  }
}

async function envia(v) {
  if (v === ultimoEnviado) return;
  ultimoEnviado = v;
  try {
    const r = await fetch('/led?duty=' + v, { method: 'POST' });
    if (r.ok) desenha(await r.json());
  } catch (e) { /* o próximo polling mostra o erro */ }
}

const slider = $('slider');
slider.addEventListener('input', () => {
  arrastando = true;
  $('valor').textContent = slider.value;
  clearTimeout(envio);                       // no máximo ~12 envios por segundo
  envio = setTimeout(() => envia(+slider.value), 80);
});
slider.addEventListener('change', () => {
  clearTimeout(envio);
  envia(+slider.value).finally(() => { arrastando = false; });
});

estado();
setInterval(estado, 500);
</script>
</body>
</html>
)HTML";
