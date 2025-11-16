/* Minimal p5.serialport demo for your ASCII line:
 * "raw a/g:\t<ax>\t<ay>\t<az>\t<gx>\t<gy>\t<gz>\r\n"
 * - 需要 p5.serialcontrol.app 在本机运行（不要在 app 里点 Open）
 * - 网页端通过 p5.serialport 连接它的 WebSocket
 */

let serial;
let portSel, btn, statusEl, wEl, dEl, sEl;

// 与板子一致
const BAUD = 38400;

// Variable Font 轴范围（Roboto Flex）
const WGHT = {min:100, max:1000};
const WDTH = {min: 25, max: 151};
const SLNT = {min:-10, max:   0};

// MPU6050 近似常数
const G_LSB    = 16384; // 1g ≈ 16384 LSB
const AX_RANGE = 1.5, AY_RANGE = 1.5; // 可按手感调
const ALPHA    = 0.35; // EMA 平滑

// 状态与平滑值
const ema = { ax:null, ay:null, az:null };

function setup(){
  noCanvas(); // 不画画布，用 DOM

  // DOM refs
  portSel  = document.getElementById('portSel');
  btn      = document.getElementById('btnConnect');
  statusEl = document.getElementById('status');
  wEl      = document.getElementById('wVal');
  dEl      = document.getElementById('dVal');
  sEl      = document.getElementById('sVal');

  // p5.serialport
  serial = new p5.SerialPort();

  // 事件
  serial.on('list', onList);
  serial.on('connected', () => setStatus('ws connected','ok')); // 连接到本机 ws
  serial.on('open',      () => setStatus('port open','ok'));
  serial.on('close',     () => setStatus('port closed','warn'));
  serial.on('error',     err => setStatus('error: ' + err,'err'));
  serial.on('data',      onData);

  // 请求端口列表
  serial.list();

  // Connect 按钮：由网页端来 open 串口（不要在 app 里点 Open）
  btn.addEventListener('click', () => {
    const port = portSel.value;
    if (!port) { setStatus('no port selected','warn'); return; }
    serial.open(port, { baudrate: BAUD }); // 与板子一致
  });
}

function draw(){
  // 若尚未平滑出有效值，不更新 UI
  if (ema.ax==null || ema.ay==null || ema.az==null) return;

  // 映射到 VF 轴
  const ax_g = clamp(ema.ax / G_LSB, -AX_RANGE, AX_RANGE);
  const ay_g = clamp(ema.ay / G_LSB, -AY_RANGE, AY_RANGE);
  const az_g = ema.az / G_LSB;
  const dz_g = clamp(az_g - 1.0, -1.2, 1.2);

  const w = Math.round( mapRange(ax_g, -AX_RANGE, AX_RANGE, WGHT.min, WGHT.max) );
  const d = Math.round( mapRange(ay_g, -AY_RANGE, AY_RANGE, WDTH.min, WDTH.max) );
  const s = Math.round( mapRange(dz_g, -1.2, 1.2, SLNT.min, SLNT.max) * 100 ) / 100;

  setCSS('--wght', w); wEl.textContent = w;
  setCSS('--wdth', d); dEl.textContent = d;
  setCSS('--slnt', s); sEl.textContent = s;
}

// ==== 串口事件处理 ====
function onList(ports){
  portSel.innerHTML = '';
  ports.forEach(p => {
    // 优先显示 /dev/cu.*（更适合用户选择）
    const opt = document.createElement('option');
    opt.value = opt.textContent = p;
    portSel.appendChild(opt);
  });
  setStatus(ports.length ? 'ports listed' : 'no ports','warn');
}

function onData(){
  const line = serial.readLine();
  if (!line) return;
  if (!line.startsWith('raw a/g:\t')) return;

  const parts = line.replace('raw a/g:\t','').trim().split('\t');
  if (parts.length !== 6) return;

  const val = s => s==='off' ? null : Number(s);
  const ax = val(parts[0]);
  const ay = val(parts[1]);
  const az = val(parts[2]);
  // gx/gy/gz 这里不使用，如需可扩展

  // 指数滑动平均（仅对非 null 的轴做）
  if (ax!=null) ema.ax = ema.ax==null ? ax : ALPHA*ax + (1-ALPHA)*ema.ax;
  if (ay!=null) ema.ay = ema.ay==null ? ay : ALPHA*ay + (1-ALPHA)*ema.ay;
  if (az!=null) ema.az = ema.az==null ? az : ALPHA*az + (1-ALPHA)*ema.az;
}

// ==== 小工具 ====
function setCSS(name, val){ document.documentElement.style.setProperty(name, val); }
function setStatus(msg, lvl='ok'){
  statusEl.textContent = 'status: ' + msg;
  statusEl.classList.remove('ok','warn','err');
  statusEl.classList.add(lvl);
}
function clamp(x,a,b){ return Math.max(a, Math.min(b, x)); }
function mapRange(x, inMin, inMax, outMin, outMax){
  const t = (x - inMin) / (inMax - inMin);
  return outMin + clamp(t, 0, 1) * (outMax - outMin);
}