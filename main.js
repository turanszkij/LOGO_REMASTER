(() => {
// ============================================================
// LOGO Remastered — WebGPU Renderer + WebAudio + WASM Host
// Zero loading screen: boots directly into Main Menu, streams
// remaining raw assets as-is in the background.
// ============================================================

const canvas = document.getElementById('game');
const notice = document.getElementById('notice');
const noticeMsg = document.getElementById('notice-msg');
const pickBtn = document.getElementById('pick-btn');
const folderInput = document.getElementById('folder-input');

const textDecoder = new TextDecoder('utf-8');
const textEncoder = new TextEncoder();

// ============================================================
// Asset Lists (Main Menu critical set vs background sets)
// ============================================================
const MENU_TXTS = [
  "DATA/SavedOption.ini", "DATA/Savedata.txt", "DATA/Bgdata.txt",
  "LANG/MainMenu/langen.txt", "LANG/MainMenu/langhu.txt"
];

const MENU_FONTS = [
  "MENU/MenuItem/Mainmenuitems", "MENU/MenuItem/Popupfont",
  "MENU/MenuItem/Submenuitems", "GAME/Stats/data"
];

const MENU_PNGS = [
  "MENU/MenuArt/clouds", "MENU/MenuArt/ground", "MENU/MenuArt/logo", "MENU/MenuArt/moon",
  "MENU/MenuArt/particle", "MENU/MenuArt/trees1", "MENU/MenuArt/trees_far1",
  "MENU/MenuItem/accept", "MENU/MenuItem/language_selector", "MENU/MenuItem/menuitem_back",
  "MENU/MenuItem/menuitem_box", "MENU/MenuItem/menuitem_exit", "MENU/MenuItem/menuitem_loadgame",
  "MENU/MenuItem/menuitem_newgame", "MENU/MenuItem/menuitem_options",
  "MENU/MenuItem/popupbutton", "MENU/MenuItem/popupmessage",
  "MENU/MenuItem/res_1080", "MENU/MenuItem/res_720", "MENU/MenuItem/res_768",
  "MENU/MenuItem/slider_base", "MENU/MenuItem/slider_slide",
  "MENU/MousePointer/arrow1", "MENU/MousePointer/arrow2", "MENU/MousePointer/arrowselect"
];

const BG_TXTS = [
  "LANG/Editor/langen.txt", "LANG/Editor/langhu.txt",
  "LANG/Hud/langen.txt", "LANG/Hud/langhu.txt",
  "LANG/Map/langen.txt", "LANG/Map/langhu.txt",
  "LANG/PauseMenu/langen.txt", "LANG/PauseMenu/langhu.txt",
  "LANG/Story/1/langen.txt", "LANG/Story/1/langhu.txt",
  "LANG/Story/2/langen.txt", "LANG/Story/2/langhu.txt",
  "LANG/Story/3/langen.txt", "LANG/Story/3/langhu.txt",
  "GAME/ENEMY DATA/Eagle.txt", "GAME/ENEMY DATA/Ghost.txt", "GAME/ENEMY DATA/Gomi.txt",
  "GAME/ENEMY DATA/Mosquito.txt", "GAME/ENEMY DATA/Snake.txt", "GAME/ENEMY DATA/Stick.txt",
  "GAME/ENEMY DATA/Tower.txt", "GAME/ENEMY DATA/Treant.txt", "GAME/ENEMY DATA/WitchBoss.txt",
  "GAME/LEVELS/customlevel-Definition.txt", "GAME/LEVELS/Definition.txt", "GAME/LEVELS/toedit.txt"
];
for (let i = 0; i <= 42; i++) BG_TXTS.push(`GAME/LEVELS/level${i}.txt`);

const BG_FONTS = [
  "SELECTOR/BigFont", "SELECTOR/SmallFont", "SELECTOR/story",
  "MENU/PauseItem/MenuFont",
  "GAME/GameFont/floatingfont",
  "GAME/Stats/indicator", "GAME/Stats/numberfont", "GAME/Stats/overfont", "GAME/Stats/StatsFont"
];

const BG_WAVS = [
  "SOUNDEFFECT/damaged0", "SOUNDEFFECT/death0", "SOUNDEFFECT/death1",
  "SOUNDEFFECT/hapci", "SOUNDEFFECT/laugh0", "SOUNDEFFECT/magic",
  "SOUNDEFFECT/potion", "SOUNDEFFECT/throw0", "SOUNDEFFECT/throw1", "SOUNDEFFECT/xp"
];

const BG_PNGS = [
  // Selector first (next screen after Main Menu)
  "SELECTOR/map", "SELECTOR/node", "SELECTOR/node_last", "SELECTOR/node_story",
  "SELECTOR/box", "SELECTOR/storybg", "SELECTOR/textbg",
  "MENU/PauseItem/bg", "HELP/game/langen", "HELP/game/langhu",
  // Core gameplay + Set 0
  "GAME/CharacterSpriteSheets/sheet1", "GAME/CharacterSpriteSheets/sheet2",
  "GAME/CharacterSpriteSheets/dead1", "GAME/CharacterSpriteSheets/dead2",
  "GAME/CharacterSpriteSheets/hitbox", "GAME/CharacterSpriteSheets/basicsheet", "GAME/CharacterSpriteSheets/dead",
  "GAME/Definitions/set0/Background/bg0", "GAME/Definitions/set0/Background/bg1",
  "GAME/Definitions/set0/Background/bg2", "GAME/Definitions/set0/Background/bg3",
  "GAME/Definitions/set0/Tile/block", "GAME/Definitions/set0/Tile/platform",
  "GAME/Definitions/set0/Tile/platform_fill", "GAME/Definitions/set0/Tile/platform_left",
  "GAME/Definitions/set0/Tile/platform_right",
  "GAME/Definitions/global/Scenery/grain", "GAME/Definitions/global/Scenery/grass",
  "GAME/Definitions/global/Scenery/grass_1", "GAME/Definitions/global/Scenery/grass_2",
  "GAME/Definitions/global/Scenery/house_0", "GAME/Definitions/global/Scenery/rock_0",
  "GAME/Definitions/global/Scenery/rock_1", "GAME/Definitions/global/Scenery/tree_0",
  "GAME/Definitions/global/Scenery/tree_1",
  "GAME/Definitions/global/Tiles/begin", "GAME/Definitions/global/Tiles/bluegate",
  "GAME/Definitions/global/Tiles/bluesmall", "GAME/Definitions/global/Tiles/bouncer",
  "GAME/Definitions/global/Tiles/deathzone", "GAME/Definitions/global/Tiles/dropzone",
  "GAME/Definitions/global/Tiles/empty", "GAME/Definitions/global/Tiles/redgate",
  "GAME/Definitions/global/Tiles/redsmall", "GAME/Definitions/global/Tiles/spikes",
  "GAME/Definitions/global/Tiles/trap",
  "GAME/Effect/blood", "GAME/Effect/gameparticle",
  "GAME/Enemy/eagle", "GAME/Enemy/fly", "GAME/Enemy/ghost", "GAME/Enemy/gomi",
  "GAME/Enemy/snake", "GAME/Enemy/stick", "GAME/Enemy/tower", "GAME/Enemy/treant",
  "GAME/InteractObject/finish_0", "GAME/InteractObject/savepoint", "GAME/InteractObject/tomap",
  "GAME/Pickup/bluekey", "GAME/Pickup/hppickup", "GAME/Pickup/magicpickup",
  "GAME/Pickup/redkey", "GAME/Pickup/xp",
  "GAME/Stats/bar_border", "GAME/Stats/Bg", "GAME/Stats/Bg2", "GAME/Stats/LevelupBg",
  "GAME/Stats/lifebar", "GAME/Stats/over", "GAME/Stats/setindicator", "GAME/Stats/xpbar",
  "GAME/Weapons/knife1", "GAME/Weapons/knife2", "GAME/Weapons/magic1",
  "GAME/Weapons/magic2", "GAME/Weapons/projectile_tower",
  // Editor
  "EDITOR/editor", "EDITOR/Center/center", "HELP/editor/langen", "HELP/editor/langhu"
];
for (let s = 1; s <= 6; s++) {
  BG_PNGS.push(
    `GAME/Definitions/set${s}/Background/bg0`,
    `GAME/Definitions/set${s}/Background/bg1`,
    `GAME/Definitions/set${s}/Background/bg2`,
    `GAME/Definitions/set${s}/Background/bg3`,
    `GAME/Definitions/set${s}/Tile/block`,
    `GAME/Definitions/set${s}/Tile/platform`,
    `GAME/Definitions/set${s}/Tile/platform_fill`,
    `GAME/Definitions/set${s}/Tile/platform_left`,
    `GAME/Definitions/set${s}/Tile/platform_right`
  );
}

// ============================================================
// Raw File Source (HTTP fetch OR local folder Files on file://)
// ============================================================
let localFiles = null; // Map<lowercase relPath, File> when using file:// folder picker
const blobUrlCache = new Map();

async function fetchRawArrayBuffer(relPath) {
  if (localFiles) {
    const f = localFiles.get(relPath.toLowerCase());
    if (!f) return null;
    return await f.arrayBuffer();
  }
  const res = await fetch(encodeURI(relPath));
  if (!res.ok) return null;
  return await res.arrayBuffer();
}

async function fetchRawText(relPath) {
  if (localFiles) {
    const f = localFiles.get(relPath.toLowerCase());
    if (!f) return null;
    return await f.text();
  }
  const res = await fetch(encodeURI(relPath));
  if (!res.ok) return null;
  return await res.text();
}

async function fetchRawBlob(relPath) {
  if (localFiles) {
    return localFiles.get(relPath.toLowerCase()) || null;
  }
  const res = await fetch(encodeURI(relPath));
  if (!res.ok) return null;
  return await res.blob();
}

function resolveAudioUrl(relPath) {
  if (localFiles) {
    const key = relPath.toLowerCase();
    if (blobUrlCache.has(key)) return blobUrlCache.get(key);
    const f = localFiles.get(key);
    if (!f) return '';
    const url = URL.createObjectURL(f);
    blobUrlCache.set(key, url);
    return url;
  }
  return encodeURI(relPath);
}

// ============================================================
// Keyboard Mapping (matches enum KeyCode in src/engine.h)
// ============================================================
const CODE_TO_KEY = {
  KeyA: 1, KeyD: 2, KeyE: 3, KeyH: 4, KeyI: 5, KeyK: 6,
  KeyL: 7, KeyN: 8, KeyO: 9, KeyS: 10, KeyW: 11,
  Space: 12, Enter: 13, NumpadEnter: 13, Escape: 14, Tab: 15, Backspace: 16,
  ShiftLeft: 17, ShiftRight: 18, ControlRight: 19,
  ArrowLeft: 20, ArrowRight: 21, ArrowUp: 22, ArrowDown: 23,
  Numpad0: 24, Digit8: 25,
  F1: 26, F2: 27, F3: 28, F4: 29, F5: 30, F6: 31, F7: 32
};

// ============================================================
// WebGPU Shader (Instanced 2D Textured Quads)
// ============================================================
const WGSL_SHADER = /* wgsl */`
struct Uniforms {
  viewport: vec2<f32>,
};
@group(0) @binding(0) var<uniform> u: Uniforms;
@group(1) @binding(0) var samp: sampler;
@group(1) @binding(1) var tex: texture_2d<f32>;

struct VsIn {
  @builtin(vertex_index) vid: u32,
  @location(0) dstRect: vec4<f32>,
  @location(1) uvRect:  vec4<f32>,
  @location(2) color:   vec4<f32>,
};

struct VsOut {
  @builtin(position) pos: vec4<f32>,
  @location(0) uv: vec2<f32>,
  @location(1) color: vec4<f32>,
};

@vertex
fn vs_main(in: VsIn) -> VsOut {
  var corners = array<vec2<f32>, 6>(
    vec2<f32>(0.0, 0.0),
    vec2<f32>(1.0, 0.0),
    vec2<f32>(0.0, 1.0),
    vec2<f32>(0.0, 1.0),
    vec2<f32>(1.0, 0.0),
    vec2<f32>(1.0, 1.0)
  );
  let c = corners[in.vid];
  let px = in.dstRect.xy + c * in.dstRect.zw;
  let ndc = vec2<f32>(
    (px.x / u.viewport.x) * 2.0 - 1.0,
    1.0 - (px.y / u.viewport.y) * 2.0
  );
  var out: VsOut;
  out.pos = vec4<f32>(ndc, 0.0, 1.0);
  out.uv = mix(in.uvRect.xy, in.uvRect.zw, c);
  out.color = in.color;
  return out;
}

@fragment
fn fs_main(in: VsOut) -> @location(0) vec4<f32> {
  return textureSample(tex, samp, in.uv) * in.color;
}
`;

// ============================================================
// Globals
// ============================================================
let gpuDevice = null;
let gpuCtx = null;
let gpuFormat = null;
let gpuPipeline = null;
let gpuSampler = null;
let gpuUniformBuf = null;
let gpuUniformBindGroup = null;
let gpuTexBindGroupLayout = null;
let gpuInstanceBuf = null;
let placeholderTex = null;

const MAX_INSTANCES = 65536;
const FLOATS_PER_INST = 12;
const instanceData = new Float32Array(MAX_INSTANCES * FLOATS_PER_INST);

const textures = [];      // { tex, view, bindGroup, width, height, loaded }
const texByPath = new Map();
const texInFlight = new Set();

const fonts = [];         // { texId, atlasW, atlasH, lineHeight, spacing, glyphs }
const fontByPath = new Map();

const vfsFiles = new Map();
const VFS_LS_PREFIX = 'LOGO_VFS_';

// Audio
let audioCtx = null;
const sfxBuffers = [];
const sfxByPath = new Map();
const rawWavBytes = new Map();
const bgmAudio = new Audio();
bgmAudio.loop = true;
let currentBgmPath = '';
let pendingBgmResume = false;
let masterVol = 0.6;

// WASM
let wasm = null;
let wasmMem = null;
let inputPtr = 0;
let logicalW = 1280;
let logicalH = 720;

// ============================================================
// Responsive Full-Viewport Aspect-Locked Canvas Sizing
// ============================================================
function resizeCanvas() {
  const winW = window.innerWidth;
  const winH = window.innerHeight;
  const aspect = logicalW / logicalH;
  let cssW = winW;
  let cssH = winW / aspect;
  if (cssH > winH) {
    cssH = winH;
    cssW = winH * aspect;
  }
  canvas.style.width = `${Math.floor(cssW)}px`;
  canvas.style.height = `${Math.floor(cssH)}px`;

  const dpr = Math.min(window.devicePixelRatio || 1, 2);
  const backW = Math.max(1, Math.round(cssW * dpr));
  const backH = Math.max(1, Math.round(cssH * dpr));
  if (canvas.width !== backW || canvas.height !== backH) {
    canvas.width = backW;
    canvas.height = backH;
  }
  if (gpuDevice && gpuUniformBuf) {
    gpuDevice.queue.writeBuffer(gpuUniformBuf, 0, new Float32Array([logicalW, logicalH]));
  }
}

window.addEventListener('resize', resizeCanvas);

// ============================================================
// WebGPU Init
// ============================================================
async function initWebGPU() {
  if (!navigator.gpu) {
    throw new Error('WebGPU is not supported in this browser. Please use a modern Chromium-based browser (Chrome/Edge) or Firefox/Safari with WebGPU enabled.');
  }
  const adapter = await navigator.gpu.requestAdapter();
  if (!adapter) throw new Error('Failed to acquire a WebGPU GPUAdapter.');
  gpuDevice = await adapter.requestDevice();
  gpuDevice.addEventListener('uncapturederror', (e) => {
    console.error('[WebGPU uncapturederror]', e.error?.message || e.error);
  });

  gpuCtx = canvas.getContext('webgpu');
  gpuFormat = navigator.gpu.getPreferredCanvasFormat();
  gpuCtx.configure({ device: gpuDevice, format: gpuFormat, alphaMode: 'opaque' });

  const shaderModule = gpuDevice.createShaderModule({ code: WGSL_SHADER });

  const uniformLayout = gpuDevice.createBindGroupLayout({
    entries: [{ binding: 0, visibility: GPUShaderStage.VERTEX, buffer: { type: 'uniform' } }],
  });
  gpuTexBindGroupLayout = gpuDevice.createBindGroupLayout({
    entries: [
      { binding: 0, visibility: GPUShaderStage.FRAGMENT, sampler: { type: 'filtering' } },
      { binding: 1, visibility: GPUShaderStage.FRAGMENT, texture: { sampleType: 'float' } },
    ],
  });

  gpuPipeline = gpuDevice.createRenderPipeline({
    layout: gpuDevice.createPipelineLayout({ bindGroupLayouts: [uniformLayout, gpuTexBindGroupLayout] }),
    vertex: {
      module: shaderModule,
      entryPoint: 'vs_main',
      buffers: [{
        arrayStride: FLOATS_PER_INST * 4,
        stepMode: 'instance',
        attributes: [
          { shaderLocation: 0, offset: 0,  format: 'float32x4' },
          { shaderLocation: 1, offset: 16, format: 'float32x4' },
          { shaderLocation: 2, offset: 32, format: 'float32x4' },
        ],
      }],
    },
    fragment: {
      module: shaderModule,
      entryPoint: 'fs_main',
      targets: [{
        format: gpuFormat,
        blend: {
          color: { srcFactor: 'src-alpha', dstFactor: 'one-minus-src-alpha', operation: 'add' },
          alpha: { srcFactor: 'one',       dstFactor: 'one-minus-src-alpha', operation: 'add' },
        },
      }],
    },
    primitive: { topology: 'triangle-list' },
  });

  gpuSampler = gpuDevice.createSampler({
    magFilter: 'linear',
    minFilter: 'linear',
    addressModeU: 'clamp-to-edge',
    addressModeV: 'clamp-to-edge',
  });

  gpuUniformBuf = gpuDevice.createBuffer({
    size: 16,
    usage: GPUBufferUsage.UNIFORM | GPUBufferUsage.COPY_DST,
  });
  gpuUniformBindGroup = gpuDevice.createBindGroup({
    layout: uniformLayout,
    entries: [{ binding: 0, resource: { buffer: gpuUniformBuf } }],
  });

  gpuInstanceBuf = gpuDevice.createBuffer({
    size: instanceData.byteLength,
    usage: GPUBufferUsage.VERTEX | GPUBufferUsage.COPY_DST,
  });

  // 1x1 transparent placeholder for on-demand background textures
  const pTex = gpuDevice.createTexture({
    size: [1, 1, 1],
    format: 'rgba8unorm',
    usage: GPUTextureUsage.TEXTURE_BINDING | GPUTextureUsage.COPY_DST,
  });
  gpuDevice.queue.writeTexture({ texture: pTex }, new Uint8Array([0, 0, 0, 0]), { bytesPerRow: 4 }, [1, 1, 1]);
  const pView = pTex.createView();
  const pBG = gpuDevice.createBindGroup({
    layout: gpuTexBindGroupLayout,
    entries: [
      { binding: 0, resource: gpuSampler },
      { binding: 1, resource: pView },
    ],
  });
  placeholderTex = { tex: pTex, view: pView, bindGroup: pBG };

  resizeCanvas();
}

function uploadGpuTexture(source, width, height, existingId = -1) {
  const tex = gpuDevice.createTexture({
    size: [width, height, 1],
    format: 'rgba8unorm',
    usage: GPUTextureUsage.TEXTURE_BINDING | GPUTextureUsage.COPY_DST | GPUTextureUsage.RENDER_ATTACHMENT,
  });
  gpuDevice.queue.copyExternalImageToTexture({ source }, { texture: tex }, [width, height]);
  const view = tex.createView();
  const bindGroup = gpuDevice.createBindGroup({
    layout: gpuTexBindGroupLayout,
    entries: [
      { binding: 0, resource: gpuSampler },
      { binding: 1, resource: view },
    ],
  });
  const entry = { tex, view, bindGroup, width, height, loaded: true };
  if (existingId >= 0) {
    textures[existingId] = entry;
    return existingId;
  }
  const id = textures.length;
  textures.push(entry);
  return id;
}

async function loadPngTexture(relPath) {
  const key = relPath.toLowerCase();
  const existing = texByPath.get(key);
  if (existing !== undefined && textures[existing]?.loaded) return existing;
  if (texInFlight.has(key)) return existing !== undefined ? existing : -1;
  texInFlight.add(key);

  let slot = existing;
  if (slot === undefined) {
    slot = textures.length;
    textures.push({
      tex: placeholderTex.tex,
      view: placeholderTex.view,
      bindGroup: placeholderTex.bindGroup,
      width: 1,
      height: 1,
      loaded: false,
    });
    texByPath.set(key, slot);
  }

  try {
    const blob = await fetchRawBlob(`Content/${relPath}.png`);
    if (blob) {
      const bmp = await createImageBitmap(blob);
      uploadGpuTexture(bmp, bmp.width, bmp.height, slot);
      bmp.close();
    }
  } finally {
    texInFlight.delete(key);
  }
  return slot;
}

// ============================================================
// Dynamic .spritefont XML Parser -> WebGPU Glyph Atlas
// ============================================================
async function loadSpriteFont(relPath) {
  const key = relPath.toLowerCase();
  if (fontByPath.has(key)) return fontByPath.get(key);

  const xmlText = await fetchRawText(`Content/${relPath}.spritefont`);
  if (!xmlText) return -1;
  const doc = new DOMParser().parseFromString(xmlText, 'application/xml');

  const fontName = doc.querySelector('FontName')?.textContent?.trim() || 'Chiller';
  const sizePt   = parseFloat(doc.querySelector('Size')?.textContent || '16');
  const spacing  = parseFloat(doc.querySelector('Spacing')?.textContent || '0');
  const style    = doc.querySelector('Style')?.textContent?.trim() || 'Regular';

  const pxSize = Math.max(10, Math.round(sizePt * 1.3333));
  const weight = style.toLowerCase().includes('bold') ? 'bold' : 'normal';
  const italic = style.toLowerCase().includes('italic') ? 'italic ' : '';

  const family = fontName.toLowerCase().includes('mono')
    ? `'${fontName}', 'Consolas', 'Courier New', monospace`
    : `'${fontName}', 'Papyrus', 'Comic Sans MS', fantasy`;
  const cssFont = `${italic}${weight} ${pxSize}px ${family}`;

  const chars = [];
  for (let cp = 32; cp <= 255; cp++) chars.push(String.fromCharCode(cp));
  for (const ch of ['ő', 'Ő', 'ű', 'Ű']) chars.push(ch);

  const measureCanvas = document.createElement('canvas');
  const mctx = measureCanvas.getContext('2d');
  mctx.font = cssFont;

  const pad = 4;
  const lineHeight = Math.ceil(pxSize * 1.22);
  const cellH = lineHeight + pad * 2;

  const metrics = [];
  for (const ch of chars) {
    const m = mctx.measureText(ch);
    const adv = Math.max(1, Math.ceil(m.width));
    const drawW = Math.max(adv, Math.ceil((m.actualBoundingBoxLeft || 0) + (m.actualBoundingBoxRight || adv))) + 4;
    metrics.push({ ch, cp: ch.codePointAt(0), adv, drawW });
  }

  const atlasW = 1024;
  let cx = pad, cy = pad;
  const glyphs = new Map();
  for (const gm of metrics) {
    if (cx + gm.drawW + pad > atlasW) { cx = pad; cy += cellH; }
    glyphs.set(gm.cp, { x: cx, y: cy, w: gm.drawW, h: lineHeight, adv: gm.adv });
    cx += gm.drawW + pad;
  }
  const atlasH = Math.min(2048, Math.max(64, 1 << Math.ceil(Math.log2(cy + cellH + pad))));

  const atlasCanvas = document.createElement('canvas');
  atlasCanvas.width = atlasW;
  atlasCanvas.height = atlasH;
  const actx = atlasCanvas.getContext('2d');
  actx.clearRect(0, 0, atlasW, atlasH);
  actx.font = cssFont;
  actx.fillStyle = '#ffffff';
  actx.textBaseline = 'top';
  actx.textAlign = 'left';

  for (const gm of metrics) {
    const g = glyphs.get(gm.cp);
    actx.fillText(gm.ch, g.x + 1, g.y + Math.floor(pxSize * 0.1));
  }

  const texId = uploadGpuTexture(atlasCanvas, atlasW, atlasH);
  const fontId = fonts.length;
  fonts.push({ texId, atlasW, atlasH, lineHeight, spacing, glyphs });
  fontByPath.set(key, fontId);
  return fontId;
}

function measureFont(fontId, str) {
  const f = fonts[fontId];
  if (!f || !str) return { w: 0, h: 0 };
  let maxW = 0, curW = 0, lines = 1;
  for (let i = 0; i < str.length; i++) {
    const ch = str[i];
    if (ch === '\n') { if (curW > maxW) maxW = curW; curW = 0; lines++; continue; }
    if (ch === '\r') continue;
    const g = f.glyphs.get(str.codePointAt(i)) || f.glyphs.get(42);
    if (g) curW += g.adv + f.spacing;
  }
  if (curW > maxW) maxW = curW;
  return { w: maxW, h: lines * f.lineHeight };
}

// ============================================================
// Audio Unlock & Playback
// ============================================================
function ensureAudioUnlocked() {
  if (!audioCtx) {
    const AC = window.AudioContext || window.webkitAudioContext;
    if (AC) audioCtx = new AC();
  }
  if (audioCtx && audioCtx.state === 'suspended') {
    audioCtx.resume().catch(() => {});
  }
  if (pendingBgmResume && bgmAudio.src) {
    pendingBgmResume = false;
    bgmAudio.play().catch(() => { pendingBgmResume = true; });
  }
}

window.addEventListener('pointerdown', ensureAudioUnlocked);
window.addEventListener('keydown', ensureAudioUnlocked);

function playSfx(sfxId, volume) {
  ensureAudioUnlocked();
  if (!audioCtx || sfxId < 0 || sfxId >= sfxBuffers.length) return;
  const playBuf = (buf) => {
    const src = audioCtx.createBufferSource();
    src.buffer = buf;
    const gain = audioCtx.createGain();
    gain.gain.value = Math.max(0, Math.min(1, volume));
    src.connect(gain);
    gain.connect(audioCtx.destination);
    src.start(0);
  };
  if (sfxBuffers[sfxId]) {
    playBuf(sfxBuffers[sfxId]);
  } else if (rawWavBytes.has(sfxId)) {
    const raw = rawWavBytes.get(sfxId).slice(0);
    rawWavBytes.delete(sfxId);
    audioCtx.decodeAudioData(raw).then((decoded) => {
      sfxBuffers[sfxId] = decoded;
      playBuf(decoded);
    }).catch(() => {});
  }
}

function playBgm(relPath, vol) {
  masterVol = Math.max(0, Math.min(1, vol));
  bgmAudio.volume = masterVol;
  const key = `Content/${relPath}.mp3`;
  if (currentBgmPath === key && !bgmAudio.paused) return;
  currentBgmPath = key;
  const url = resolveAudioUrl(key);
  if (!url) return;
  bgmAudio.src = url;
  bgmAudio.currentTime = 0;
  bgmAudio.play().catch(() => { pendingBgmResume = true; });
}

// ============================================================
// Concurrency Pool & Two-Stage Asset Loading (Instant Main Menu!)
// ============================================================
async function runPool(items, concurrency, fn) {
  let idx = 0;
  const workers = [];
  for (let w = 0; w < concurrency; w++) {
    workers.push((async () => {
      while (idx < items.length) {
        const item = items[idx++];
        await fn(item);
      }
    })());
  }
  await Promise.all(workers);
}

async function loadTxtFile(path) {
  const key = path.toLowerCase();
  if (vfsFiles.has(key)) return;
  const ab = await fetchRawArrayBuffer(path);
  if (ab) vfsFiles.set(key, new Uint8Array(ab));
}

function applyLocalStorageVfs() {
  try {
    for (let i = 0; i < localStorage.length; i++) {
      const k = localStorage.key(i);
      if (k && k.startsWith(VFS_LS_PREFIX)) {
        const rel = k.slice(VFS_LS_PREFIX.length).toLowerCase();
        const val = localStorage.getItem(k);
        if (val !== null) vfsFiles.set(rel, textEncoder.encode(val));
      }
    }
  } catch (_) {}
}

async function loadMenuAssetsOnly() {
  await Promise.all([
    runPool(MENU_TXTS, 8, loadTxtFile),
    runPool(MENU_FONTS, 4, loadSpriteFont),
    runPool(MENU_PNGS, 12, loadPngTexture),
  ]);
  applyLocalStorageVfs();
}

function startBackgroundAssetLoading() {
  // Stream remaining game data silently while player is on the Main Menu
  (async () => {
    await Promise.all([
      runPool(BG_TXTS, 16, loadTxtFile),
      runPool(BG_FONTS, 6, loadSpriteFont),
      runPool(BG_WAVS, 10, async (path) => {
        const key = path.toLowerCase();
        if (sfxByPath.has(key)) return;
        const id = sfxBuffers.length;
        sfxBuffers.push(null);
        sfxByPath.set(key, id);
        const ab = await fetchRawArrayBuffer(`Content/${path}.wav`);
        if (ab) rawWavBytes.set(id, ab);
      }),
    ]);
    applyLocalStorageVfs();
    await runPool(BG_PNGS, 10, loadPngTexture);
  })();
}

// ============================================================
// WASM Imports
// ============================================================
function readWasmStr(ptr, len) {
  return textDecoder.decode(new Uint8Array(wasmMem.buffer, ptr, len));
}

function buildWasmImports() {
  return {
    env: {
      js_tex_load(ptr, len) {
        const orig = readWasmStr(ptr, len);
        const key = orig.toLowerCase();
        const id = texByPath.get(key);
        if (id !== undefined) return id;
        // Not loaded yet: reserve placeholder slot and kick off immediate load
        const slot = textures.length;
        textures.push({
          tex: placeholderTex.tex,
          view: placeholderTex.view,
          bindGroup: placeholderTex.bindGroup,
          width: 1,
          height: 1,
          loaded: false,
        });
        texByPath.set(key, slot);
        loadPngTexture(orig);
        return slot;
      },
      js_tex_width(texId) {
        return (texId >= 0 && texId < textures.length) ? textures[texId].width : 0;
      },
      js_tex_height(texId) {
        return (texId >= 0 && texId < textures.length) ? textures[texId].height : 0;
      },
      js_font_load(ptr, len) {
        const p = readWasmStr(ptr, len).toLowerCase();
        const id = fontByPath.get(p);
        return id !== undefined ? id : (fonts.length > 0 ? 0 : -1);
      },
      js_font_measure_w(fontId, ptr, len) {
        return measureFont(fontId, readWasmStr(ptr, len)).w;
      },
      js_font_measure_h(fontId, ptr, len) {
        return measureFont(fontId, readWasmStr(ptr, len)).h;
      },
      js_sfx_load(ptr, len) {
        const p = readWasmStr(ptr, len).toLowerCase();
        const id = sfxByPath.get(p);
        return id !== undefined ? id : -1;
      },
      js_sfx_play(sfxId, vol) {
        playSfx(sfxId, vol);
      },
      js_bgm_play(ptr, len, vol) {
        playBgm(readWasmStr(ptr, len), vol);
      },
      js_bgm_volume(vol) {
        masterVol = Math.max(0, Math.min(1, vol));
        bgmAudio.volume = masterVol;
      },
      js_vfs_exists(ptr, len) {
        return vfsFiles.has(readWasmStr(ptr, len).toLowerCase()) ? 1 : 0;
      },
      js_vfs_read(ptr, len, dstPtr, maxLen) {
        const data = vfsFiles.get(readWasmStr(ptr, len).toLowerCase());
        if (!data) return -1;
        const n = Math.min(data.length, maxLen);
        new Uint8Array(wasmMem.buffer, dstPtr, n).set(data.subarray(0, n));
        return n;
      },
      js_vfs_write(ptr, len, srcPtr, srcLen) {
        const p = readWasmStr(ptr, len);
        const bytes = new Uint8Array(wasmMem.buffer, srcPtr, srcLen).slice();
        vfsFiles.set(p.toLowerCase(), bytes);
        try {
          localStorage.setItem(VFS_LS_PREFIX + p.toLowerCase(), textDecoder.decode(bytes));
        } catch (_) {}
      },
      js_set_display(w, h, fullscreen) {
        logicalW = w;
        logicalH = h;
        resizeCanvas();
        if (fullscreen && !document.fullscreenElement) {
          document.documentElement.requestFullscreen?.().catch(() => {});
        } else if (!fullscreen && document.fullscreenElement) {
          document.exitFullscreen?.().catch(() => {});
        }
      },
      js_set_cursor_visible(visible) {
        canvas.style.cursor = visible ? 'default' : 'none';
      },
      js_request_exit() {
        bgmAudio.pause();
        window.close();
        pickBtn.style.display = 'none';
        noticeMsg.innerHTML = 'Thanks for playing <b>LOGO</b>!<br><br>Click anywhere or press any key to return to the game.';
        notice.classList.add('visible');
        const resume = () => {
          notice.classList.remove('visible');
          if (bgmAudio.src) bgmAudio.play().catch(() => {});
          window.removeEventListener('pointerdown', resume);
          window.removeEventListener('keydown', resume);
        };
        setTimeout(() => {
          window.addEventListener('pointerdown', resume);
          window.addEventListener('keydown', resume);
        }, 250);
      },
      js_log(ptr, len) {
        console.log('[LOGO WASM]', readWasmStr(ptr, len));
      },
    },
  };
}

// ============================================================
// Input Handling (Keyboard + Mouse + Gamepad + 1-Tick Tap Latching)
// ============================================================
const keyPhysical = new Uint8Array(64);
const keyLatched  = new Uint8Array(64);
const mousePhysical = new Uint8Array(3);
const mouseLatched  = new Uint8Array(3);

function flushInputLatches() {
  if (!wasmMem) return;
  const u8 = new Uint8Array(wasmMem.buffer, inputPtr);
  for (let i = 0; i < 64; i++) {
    if (keyLatched[i]) {
      keyLatched[i] = 0;
      if (!keyPhysical[i]) u8[i] = 0;
    }
  }
  for (let b = 0; b < 3; b++) {
    if (mouseLatched[b]) {
      mouseLatched[b] = 0;
      if (!mousePhysical[b]) u8[72 + b] = 0;
    }
  }
}

function setupInput() {
  const setKey = (code, down) => {
    const k = CODE_TO_KEY[code];
    if (k !== undefined && wasmMem) {
      const u8 = new Uint8Array(wasmMem.buffer, inputPtr, 64);
      keyPhysical[k] = down ? 1 : 0;
      if (down) {
        u8[k] = 1;
        keyLatched[k] = 1;
      } else if (!keyLatched[k]) {
        u8[k] = 0;
      }
    }
  };

  window.addEventListener('keydown', (e) => {
    if (CODE_TO_KEY[e.code] !== undefined) {
      if (['Space', 'Tab', 'ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight', 'Backspace',
           'F1', 'F2', 'F3', 'F4', 'F5', 'F6', 'F7'].includes(e.code)) {
        e.preventDefault();
      }
      setKey(e.code, true);
    }
  });

  window.addEventListener('keyup', (e) => setKey(e.code, false));

  const updateMousePos = (e) => {
    if (!wasmMem) return;
    const rect = canvas.getBoundingClientRect();
    if (rect.width <= 0 || rect.height <= 0) return;
    const mx = Math.round(((e.clientX - rect.left) / rect.width) * logicalW);
    const my = Math.round(((e.clientY - rect.top) / rect.height) * logicalH);
    const dv = new DataView(wasmMem.buffer, inputPtr);
    dv.setInt32(64, mx, true);
    dv.setInt32(68, my, true);
  };

  canvas.addEventListener('mousemove', updateMousePos);
  canvas.addEventListener('mousedown', (e) => {
    e.preventDefault();
    canvas.focus();
    updateMousePos(e);
    if (!wasmMem) return;
    const u8 = new Uint8Array(wasmMem.buffer, inputPtr);
    const idx = e.button === 0 ? 0 : e.button === 2 ? 1 : e.button === 1 ? 2 : -1;
    if (idx >= 0) {
      mousePhysical[idx] = 1;
      mouseLatched[idx] = 1;
      u8[72 + idx] = 1;
    }
  });
  window.addEventListener('mouseup', (e) => {
    if (!wasmMem) return;
    const u8 = new Uint8Array(wasmMem.buffer, inputPtr);
    const idx = e.button === 0 ? 0 : e.button === 2 ? 1 : e.button === 1 ? 2 : -1;
    if (idx >= 0) {
      mousePhysical[idx] = 0;
      if (!mouseLatched[idx]) u8[72 + idx] = 0;
    }
  });
  canvas.addEventListener('contextmenu', (e) => e.preventDefault());

  const setActive = (active) => {
    if (!wasmMem) return;
    const u8 = new Uint8Array(wasmMem.buffer, inputPtr);
    u8[75] = active ? 1 : 0;
    if (!active) {
      keyPhysical.fill(0);
      keyLatched.fill(0);
      mousePhysical.fill(0);
      mouseLatched.fill(0);
      u8.fill(0, 0, 64);
      u8[72] = u8[73] = u8[74] = 0;
    }
  };
  window.addEventListener('blur', () => setActive(false));
  window.addEventListener('focus', () => setActive(true));
  document.addEventListener('visibilitychange', () => setActive(!document.hidden));
}

function pollGamepads() {
  if (!wasmMem || !navigator.getGamepads) return;
  const pads = navigator.getGamepads();
  const dv = new DataView(wasmMem.buffer, inputPtr);
  const u8 = new Uint8Array(wasmMem.buffer, inputPtr);
  for (let p = 0; p < 2; p++) {
    const base = 76 + p * 20;
    const gp = pads[p];
    if (!gp) {
      for (let i = 0; i < 10; i++) u8[base + i] = 0;
      dv.setFloat32(base + 12, 0, true);
      dv.setFloat32(base + 16, 0, true);
      continue;
    }
    const b = (idx) => (gp.buttons[idx]?.pressed ? 1 : 0);
    const lx = gp.axes[0] || 0;
    const ly = gp.axes[1] || 0;
    const rx = Math.abs(gp.axes[2] || 0) > 0.18 ? gp.axes[2] : 0;
    const ry = Math.abs(gp.axes[3] || 0) > 0.18 ? -gp.axes[3] : 0;
    u8[base + 0] = (b(14) || lx < -0.4) ? 1 : 0;
    u8[base + 1] = (b(15) || lx >  0.4) ? 1 : 0;
    u8[base + 2] = (b(12) || ly < -0.4) ? 1 : 0;
    u8[base + 3] = (b(13) || ly >  0.4) ? 1 : 0;
    u8[base + 4] = b(0);
    u8[base + 5] = b(1);
    u8[base + 6] = b(2);
    u8[base + 7] = b(3);
    u8[base + 8] = b(9);
    u8[base + 9] = b(8);
    dv.setFloat32(base + 12, rx, true);
    dv.setFloat32(base + 16, ry, true);
  }
}

// ============================================================
// WebGPU Frame Submission
// ============================================================
function renderFrame() {
  wasm.wasm_render();

  const cmdPtr   = wasm.wasm_get_cmd_ptr();
  const cmdCount = wasm.wasm_get_cmd_count();
  const txtPtr   = wasm.wasm_get_text_pool_ptr();

  const buf = wasmMem.buffer;
  const u32 = new Uint32Array(buf, cmdPtr, cmdCount * 12);
  const i32 = new Int32Array(buf, cmdPtr, cmdCount * 12);
  const f32 = new Float32Array(buf, cmdPtr, cmdCount * 12);
  const txtBytes = new Uint8Array(buf, txtPtr);

  let sx = 1.0, sy = 1.0, tx = 0.0, ty = 0.0;
  let instCount = 0;
  const batches = [];

  const pushQuad = (texId, dx, dy, dw, dh, u0, v0, u1, v1, r, g, b, a) => {
    if (instCount >= MAX_INSTANCES || texId < 0 || texId >= textures.length) return;
    const off = instCount * FLOATS_PER_INST;
    instanceData[off + 0]  = dx;
    instanceData[off + 1]  = dy;
    instanceData[off + 2]  = dw;
    instanceData[off + 3]  = dh;
    instanceData[off + 4]  = u0;
    instanceData[off + 5]  = v0;
    instanceData[off + 6]  = u1;
    instanceData[off + 7]  = v1;
    instanceData[off + 8]  = r;
    instanceData[off + 9]  = g;
    instanceData[off + 10] = b;
    instanceData[off + 11] = a;

    const last = batches.length > 0 ? batches[batches.length - 1] : null;
    if (last && last.texId === texId) {
      last.count++;
    } else {
      batches.push({ texId, start: instCount, count: 1 });
    }
    instCount++;
  };

  for (let c = 0; c < cmdCount; c++) {
    const base = c * 12;
    const type = u32[base];
    if (type === 0) {
      sx = f32[base + 2]; sy = f32[base + 3]; tx = f32[base + 4]; ty = f32[base + 5];
    } else if (type === 1) {
      const texId = i32[base + 1];
      const tex = textures[texId];
      if (!tex || !tex.loaded) continue;
      const dx = f32[base + 2] * sx + tx;
      const dy = f32[base + 3] * sy + ty;
      const dw = f32[base + 4] * sx;
      const dh = f32[base + 5] * sy;
      const srcX = i32[base + 6];
      const srcY = i32[base + 7];
      const srcW = i32[base + 8];
      const srcH = i32[base + 9];
      let u0 = 0, v0 = 0, u1 = 1, v1 = 1;
      if (srcW > 0 && srcH > 0) {
        u0 = srcX / tex.width;
        v0 = srcY / tex.height;
        u1 = (srcX + srcW) / tex.width;
        v1 = (srcY + srcH) / tex.height;
      }
      const rgba = u32[base + 10];
      pushQuad(texId, dx, dy, dw, dh, u0, v0, u1, v1,
        (rgba & 0xFF) / 255, ((rgba >> 8) & 0xFF) / 255,
        ((rgba >> 16) & 0xFF) / 255, ((rgba >>> 24) & 0xFF) / 255);
    } else if (type === 2) {
      const fontId = i32[base + 1];
      const f = fonts[fontId];
      if (!f) continue;
      const startX = f32[base + 2];
      const startY = f32[base + 3];
      const textOff = i32[base + 6];
      const textLen = i32[base + 7];
      const rgba = u32[base + 10];
      const r = (rgba & 0xFF) / 255;
      const g = ((rgba >> 8) & 0xFF) / 255;
      const b = ((rgba >> 16) & 0xFF) / 255;
      const a = ((rgba >>> 24) & 0xFF) / 255;

      const str = textDecoder.decode(txtBytes.subarray(textOff, textOff + textLen));
      let penX = startX;
      let penY = startY;
      for (let i = 0; i < str.length; i++) {
        const ch = str[i];
        if (ch === '\n') { penX = startX; penY += f.lineHeight; continue; }
        if (ch === '\r') continue;
        const gl = f.glyphs.get(str.codePointAt(i)) || f.glyphs.get(42);
        if (!gl) continue;
        if (ch !== ' ') {
          pushQuad(
            f.texId,
            penX * sx + tx, penY * sy + ty, gl.w * sx, gl.h * sy,
            gl.x / f.atlasW, gl.y / f.atlasH,
            (gl.x + gl.w) / f.atlasW, (gl.y + gl.h) / f.atlasH,
            r, g, b, a
          );
        }
        penX += gl.adv + f.spacing;
      }
    }
  }

  if (instCount > 0) {
    gpuDevice.queue.writeBuffer(gpuInstanceBuf, 0, instanceData.subarray(0, instCount * FLOATS_PER_INST));
  }

  const encoder = gpuDevice.createCommandEncoder();
  const pass = encoder.beginRenderPass({
    colorAttachments: [{
      view: gpuCtx.getCurrentTexture().createView(),
      loadOp: 'clear',
      storeOp: 'store',
      clearValue: { r: 240 / 255, g: 1.0, b: 1.0, a: 1.0 },
    }],
  });

  pass.setPipeline(gpuPipeline);
  pass.setBindGroup(0, gpuUniformBindGroup);
  pass.setVertexBuffer(0, gpuInstanceBuf);

  for (let b = 0; b < batches.length; b++) {
    const batch = batches[b];
    pass.setBindGroup(1, textures[batch.texId].bindGroup);
    pass.draw(6, batch.count, 0, batch.start);
  }

  pass.end();
  gpuDevice.queue.submit([encoder.finish()]);
}

// ============================================================
// Start Engine Directly into Main Menu (No Loading Screen!)
// ============================================================
async function startEngine() {
  try {
    await initWebGPU();

    // Load only Main Menu assets + game.wasm in parallel (~1.1 MB -> instant)
    const [wasmBytes] = await Promise.all([
      fetchRawArrayBuffer('game.wasm'),
      loadMenuAssetsOnly(),
    ]);
    if (!wasmBytes) {
      throw new Error('Could not find game.wasm. Make sure you selected the LOGO_REMASTER folder.');
    }

    const inst = (await WebAssembly.instantiate(wasmBytes, buildWasmImports())).instance;
    wasm = inst.exports;
    wasmMem = wasm.memory;
    inputPtr = wasm.wasm_get_input_ptr();

    setupInput();
    wasm.wasm_init((Date.now() & 0xffffffff) >>> 0);

    notice.classList.remove('visible');
    canvas.focus();

    // Render Main Menu immediately on frame 1, stream remaining assets in background
    renderFrame();
    startBackgroundAssetLoading();

    let lastTime = performance.now();
    const frame = (now) => {
      const dt = (now - lastTime) / 1000;
      lastTime = now;

      pollGamepads();
      wasm.wasm_tick(dt);
      flushInputLatches();
      renderFrame();

      requestAnimationFrame(frame);
    };
    requestAnimationFrame(frame);
  } catch (err) {
    console.error(err);
    pickBtn.style.display = 'none';
    noticeMsg.textContent = `Error: ${err.message || err}`;
    notice.classList.add('visible');
  }
}

// ============================================================
// Entry Point
// ============================================================
if (location.protocol === 'file:') {
  // Browsers block fetch() of raw .wasm / asset files over file://.
  // Offer a 1-click folder picker to read the raw files directly on file://,
  // or advise running play.bat / GitHub Pages for zero-click launch.
  noticeMsg.innerHTML =
    'Your browser blocks automatic loading of raw <code>.wasm</code> and asset files over <code>file://</code>.<br>' +
    'Click below to select the <code>LOGO_REMASTER</code> folder directly, or double-click <code>play.bat</code> (or host on GitHub Pages) to launch straight into the Main Menu.';
  pickBtn.style.display = 'inline-block';
  notice.classList.add('visible');

  pickBtn.addEventListener('click', () => folderInput.click());
  folderInput.addEventListener('change', () => {
    const files = folderInput.files;
    if (!files || files.length === 0) return;
    localFiles = new Map();
    for (let i = 0; i < files.length; i++) {
      const f = files[i];
      // Strip top-level folder name from webkitRelativePath (e.g. "LOGO_REMASTER/Content/..." -> "content/...")
      const rel = f.webkitRelativePath.replace(/^[^/\\]+[/\\]/, '').replace(/\\/g, '/').toLowerCase();
      localFiles.set(rel, f);
    }
    notice.classList.remove('visible');
    startEngine();
  });
} else {
  startEngine();
}
})();
