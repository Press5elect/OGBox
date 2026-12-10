// OGBox - hakuX for PS5. Copyright (C) 2026 Press5elect. SPDX-License-Identifier: GPL-3.0-or-later.
// Additional terms (GPL-3.0 section 7(b)): keep the attribution "OGBox by Press5elect"; see NOTICE.
// The startup video (ps5/art/intro, README.md there): the reactor, the orb, the four camera paths, the timeline and the post
// (three.js 0.187.0, MIT). Every model is built here from primitives; the logo is ps5/art/ogbox-logo.png.
import * as THREE from 'three';
import { EffectComposer } from 'three/addons/postprocessing/EffectComposer.js';
import { RenderPass } from 'three/addons/postprocessing/RenderPass.js';
import { UnrealBloomPass } from 'three/addons/postprocessing/UnrealBloomPass.js';
import { OutputPass } from 'three/addons/postprocessing/OutputPass.js';

const W = 1920, H = 1080;
const T = { orb: 0.5, wake: 1.2, flare: 5.3, logo: 6.0, fade: 7.4, end: 8.0 };
const sm = (a, b, x) => { const t = Math.min(1, Math.max(0, (x - a) / (b - a))); return t * t * (3 - 2 * t); };
const lerp = (a, b, t) => a + (b - a) * t;
const V = (x, y, z) => new THREE.Vector3(x, y, z);
const at = (m, p) => { m.position.copy(p); return m; };
function rng(a) { return () => { a |= 0; a = a + 0x6D2B79F5 | 0; let t = Math.imul(a ^ a >>> 15, 1 | a); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; }; }
const R = rng(5150);

const renderer = new THREE.WebGLRenderer({ antialias: true, preserveDrawingBuffer: true });
renderer.setSize(W, H); renderer.setPixelRatio(1);
renderer.toneMapping = THREE.ACESFilmicToneMapping; renderer.toneMappingExposure = 1.05;
document.body.appendChild(renderer.domElement);
const scene = new THREE.Scene();
const FOG = new THREE.Color(0x06210a);
scene.background = new THREE.Color(0x000000);
scene.fog = new THREE.FogExp2(FOG, 0.06);
const camLight = new THREE.PointLight(0x9cff70, 0, 18, 1.3);
const cam = new THREE.PerspectiveCamera(48, W / H, 0.05, 200);

// ---------------------------------------------------------------- materials
const steel = new THREE.MeshStandardMaterial({ color: 0x5c7258, metalness: 0.55, roughness: 0.42 });
const dark = new THREE.MeshStandardMaterial({ color: 0x26321f, metalness: 0.5, roughness: 0.55 });
const podMat = new THREE.MeshStandardMaterial({ color: 0x0a1a08, emissive: 0x58ff20, emissiveIntensity: 0, metalness: 0.3, roughness: 0.4 });
const pilotMat = new THREE.MeshBasicMaterial({ color: 0x8cff4a });

// ---------------------------------------------------------------- the machine: two hubs, radiating pipes with flanges and joints
const machine = new THREE.Group(); scene.add(machine);
function pipe(a, b, r, mat = steel) {
  const d = b.clone().sub(a), len = d.length();
  const g = new THREE.CylinderGeometry(r, r, len, 20, 1, true);
  const m = new THREE.Mesh(g, mat); m.position.copy(a).add(b).multiplyScalar(0.5);
  m.quaternion.setFromUnitVectors(V(0, 1, 0), d.normalize()); machine.add(m);
  // flanges along it
  const n = Math.max(1, Math.floor(len / 2.2));
  for (let i = 1; i <= n; i++) { const f = new THREE.Mesh(new THREE.CylinderGeometry(r * 1.55, r * 1.55, r * 0.5, 24), dark);
    f.position.copy(a).lerp(b, i / (n + 1)); f.quaternion.copy(m.quaternion); machine.add(f);
    for (let k = 0; k < 6; k++) { const bolt = new THREE.Mesh(new THREE.SphereGeometry(r * 0.16, 8, 6), steel); const ang = k / 6 * Math.PI * 2;
      bolt.position.set(Math.cos(ang) * r * 1.35, r * 0.3, Math.sin(ang) * r * 1.35); f.add(bolt); } }
  return m;
}
function joint(p, r) { const s = new THREE.Mesh(new THREE.SphereGeometry(r, 24, 16), steel); s.position.copy(p); machine.add(s);
  const c = new THREE.Mesh(new THREE.TorusGeometry(r * 1.02, r * 0.18, 10, 32), dark); c.position.copy(p); c.rotation.x = Math.PI / 2; machine.add(c); }

// upper hub: a crown with seven pods looking down at the orb
const UP = 3.4, LO = -3.2;
const crown = new THREE.Group(); crown.position.y = UP; machine.add(crown);
crown.add(at(new THREE.Mesh(new THREE.CylinderGeometry(2.0, 1.4, 1.2, 48), steel), V(0, 0.6, 0)));
for (const [y, r, t] of [[0, 1.55, 0.22], [0.35, 1.85, 0.16], [0.75, 2.05, 0.2]]) { const ring = new THREE.Mesh(new THREE.TorusGeometry(r, t, 16, 72), dark); ring.rotation.x = Math.PI / 2; ring.position.y = y; crown.add(ring); }
crown.add(at(new THREE.Mesh(new THREE.CylinderGeometry(0.5, 0.6, 3.5, 24), steel), V(0, 2.6, 0)));
const pods = [];
for (let i = 0; i < 7; i++) { const a = i / 6 * Math.PI * 2, r = i === 6 ? 0 : 0.78;
  const pod = new THREE.Mesh(new THREE.SphereGeometry(0.3, 20, 14, 0, Math.PI * 2, 0, Math.PI / 2), podMat.clone()); pod.rotation.x = Math.PI;
  pod.position.set(Math.cos(a) * r, -0.02, Math.sin(a) * r); crown.add(pod); pods.push(pod);
  const cup = new THREE.Mesh(new THREE.TorusGeometry(0.33, 0.06, 8, 24), steel); cup.rotation.x = Math.PI / 2; cup.position.copy(pod.position); crown.add(cup); }
// clamp arms around the crown rim
for (let i = 0; i < 8; i++) { const a = i / 8 * Math.PI * 2 + 0.2; const arm = new THREE.Mesh(new THREE.BoxGeometry(0.16, 0.7, 0.3), dark);
  arm.position.set(Math.cos(a) * 1.75, -0.2, Math.sin(a) * 1.75); arm.rotation.y = -a; arm.rotation.z = 0.35; crown.add(arm);
  const tip = new THREE.Mesh(new THREE.SphereGeometry(0.06, 8, 6), pilotMat); tip.position.set(Math.cos(a) * 1.62, -0.58, Math.sin(a) * 1.62); crown.add(tip); }

// lower hub: a receiver bowl with three clamps
const base = new THREE.Group(); base.position.y = LO; machine.add(base);
base.add(at(new THREE.Mesh(new THREE.CylinderGeometry(1.3, 1.9, 1.0, 48), steel), V(0, -0.5, 0)));
for (const [y, r] of [[0, 1.15], [-0.35, 1.6], [-0.9, 2.1]]) { const ring = new THREE.Mesh(new THREE.TorusGeometry(r, 0.13, 14, 64), dark); ring.rotation.x = Math.PI / 2; ring.position.y = y; base.add(ring); }
const pool = new THREE.Mesh(new THREE.CircleGeometry(1.1, 48), new THREE.MeshBasicMaterial({ color: 0x1d6a10 })); pool.rotation.x = -Math.PI / 2; pool.position.y = 0.01; base.add(pool);
for (let i = 0; i < 3; i++) { const a = i / 3 * Math.PI * 2 + 0.5; const g = new THREE.Group(); g.position.set(Math.cos(a) * 1.25, 0, Math.sin(a) * 1.25); g.rotation.y = -a;
  g.add(at(new THREE.Mesh(new THREE.CylinderGeometry(0.09, 0.12, 0.7, 12), steel), V(0, 0.35, 0)));
  const head = new THREE.Mesh(new THREE.BoxGeometry(0.34, 0.16, 0.22), dark); head.position.set(-0.1, 0.72, 0); head.rotation.z = -0.5; g.add(head);
  const led = new THREE.Mesh(new THREE.SphereGeometry(0.05, 8, 6), pilotMat); led.position.set(-0.24, 0.8, 0); g.add(led); base.add(g); }
base.add(at(new THREE.Mesh(new THREE.CylinderGeometry(0.5, 0.6, 4, 24), steel), V(0, -3, 0)));

// radiating pipes from each hub, with elbow joints and posts
const spokes = [];
for (let i = 0; i < 6; i++) { const a = i / 6 * Math.PI * 2 + 0.3; spokes.push({ a, y: UP + 0.5, r: 0.22 + R() * 0.12 }); }
for (let i = 0; i < 6; i++) { const a = i / 6 * Math.PI * 2 + 0.8; spokes.push({ a, y: LO - 0.4, r: 0.22 + R() * 0.12 }); }
for (const s of spokes) {
  const dir = V(Math.cos(s.a), (R() - 0.5) * 0.25, Math.sin(s.a)).normalize();
  const a = V(Math.cos(s.a) * 1.9, s.y, Math.sin(s.a) * 1.9), j = a.clone().add(dir.clone().multiplyScalar(3.5 + R() * 1.5)), e = j.clone().add(dir.clone().multiplyScalar(9));
  pipe(a, j, s.r); joint(j, s.r * 1.9); pipe(j, e, s.r);
  const up = j.clone().add(V(0, (s.y > 0 ? 1 : -1) * (5 + R() * 3), 0)); pipe(j, up, s.r * 0.7);
  if (R() < 0.6) { const down = j.clone().add(V(0, (s.y > 0 ? -1 : 1) * (2.5 + R() * 1.5), 0)); pipe(j, down, s.r * 0.6); joint(down, s.r * 1.2); }
}
// coiled conduit near the base, the foreground silhouettes
for (let i = 0; i < 5; i++) { const a = i / 5 * Math.PI * 2 + 0.1; const t = new THREE.Mesh(new THREE.TorusGeometry(1.0 + R() * 0.4, 0.28, 16, 48, Math.PI * (1.1 + R() * 0.5)), dark);
  t.position.set(Math.cos(a) * 3.4, LO - 0.6 + R() * 0.4, Math.sin(a) * 3.4); t.rotation.set(R() * 0.6, -a + Math.PI / 2, R() * 0.6); machine.add(t); }

// ---------------------------------------------------------------- the orb: green liquid with bulges, a white-hot core at the flare
const orbU = { t: { value: 0 }, grow: { value: 0 }, heat: { value: 0 } };
const orbMat = new THREE.ShaderMaterial({
  uniforms: orbU, fog: false,
  vertexShader: `
    uniform float t, grow; varying vec3 vN, vV; varying float vB;
    float h(vec3 p){ return fract(sin(dot(p, vec3(12.9898,78.233,37.719)))*43758.5453); }
    float n3(vec3 p){ vec3 i=floor(p), f=fract(p); f=f*f*(3.-2.*f);
      return mix(mix(mix(h(i),h(i+vec3(1,0,0)),f.x),mix(h(i+vec3(0,1,0)),h(i+vec3(1,1,0)),f.x),f.y),
                 mix(mix(h(i+vec3(0,0,1)),h(i+vec3(1,0,1)),f.x),mix(h(i+vec3(0,1,1)),h(i+vec3(1,1,1)),f.x),f.y),f.z); }
    float bump(vec3 p){ return n3(p*1.7 + vec3(0., t*.9, t*.5))*.75 + n3(p*3.9 - t*1.2)*.25; }
    void main(){
      vec3 p = normalize(position);
      float b = bump(p); vB = b;
      vec3 q = p * grow * (1. + (b-.45)*.65);
      // a cheap normal from the bumped neighbours
      vec3 tA = normalize(cross(p, vec3(0.,1.,.1))), tB = cross(p, tA);
      vec3 pa = normalize(p + tA*.02), pb = normalize(p + tB*.02);
      vec3 qa = pa * grow * (1. + (bump(pa)-.45)*.65), qb = pb * grow * (1. + (bump(pb)-.45)*.65);
      vec3 n = normalize(cross(qa - q, qb - q)); if (dot(n, p) < 0.) n = -n;
      vec4 mv = modelViewMatrix * vec4(q,1.);
      vN = normalize(normalMatrix * n); vV = normalize(-mv.xyz);
      gl_Position = projectionMatrix * mv; }`,
  fragmentShader: `
    uniform float heat; varying vec3 vN, vV; varying float vB;
    void main(){
      float ndv = max(dot(vN, vV), 0.);
      vec3 base = vec3(.10, .80, .02);
      vec3 c = base * (.26 + .34*ndv) + vec3(.3,1.,.12) * pow(1.-ndv, 3.) * .3;
      c += vec3(.9,1.,.7) * pow(ndv, 5.) * heat * 1.1;
      c += vec3(.6,1.,.4) * pow(max(dot(reflect(-vV, vN), normalize(vec3(.3,1.,.4))),0.), 24.) * .8;
      gl_FragColor = vec4(c, 1.); }`,
});
const orb = new THREE.Mesh(new THREE.IcosahedronGeometry(1, 40), orbMat); orb.scale.setScalar(0.55); scene.add(orb);
const glowTex = (() => { const c = document.createElement('canvas'); c.width = c.height = 256; const g = c.getContext('2d');
  const r = g.createRadialGradient(128, 128, 0, 128, 128, 128); r.addColorStop(0, 'rgba(190,255,140,1)'); r.addColorStop(.2, 'rgba(80,220,30,.5)'); r.addColorStop(.55, 'rgba(30,120,10,.12)'); r.addColorStop(1, 'rgba(0,40,0,0)');
  g.fillStyle = r; g.fillRect(0, 0, 256, 256); return new THREE.CanvasTexture(c); })();
const sprite = (o = 1) => new THREE.Sprite(new THREE.SpriteMaterial({ map: glowTex, blending: THREE.AdditiveBlending, depthWrite: false, transparent: true, opacity: o, fog: false }));
const halo = sprite(); scene.add(halo);
const haze = sprite(0); scene.add(haze); haze.material.depthTest = false; haze.renderOrder = -1;
const light = new THREE.PointLight(0x6dff2a, 0, 40, 1.4); scene.add(light);
const crownLight = new THREE.SpotLight(0x7dff40, 0, 14, 0.6, 0.7, 1.2); crownLight.position.set(0, UP - 0.1, 0); crownLight.target.position.set(0, 0, 0); scene.add(crownLight, crownLight.target);
scene.add(new THREE.HemisphereLight(0x1a3a14, 0x000000, 0.6)); scene.add(camLight);
// a shaft of light from the crown down to the orb, and one from the orb to the bowl
function shaft(y0, y1, r0, r1) { const g = new THREE.CylinderGeometry(r1, r0, Math.abs(y1 - y0), 32, 1, true);
  const m = new THREE.Mesh(g, new THREE.ShaderMaterial({ transparent: true, depthWrite: false, blending: THREE.AdditiveBlending, side: THREE.DoubleSide, uniforms: { k: { value: 0 } },
    vertexShader: 'varying vec3 vN, vV; varying float vY; void main(){ vec4 mv = modelViewMatrix*vec4(position,1.); vN = normalize(normalMatrix*normal); vV = normalize(-mv.xyz); vY = uv.y; gl_Position = projectionMatrix*mv; }',
    fragmentShader: 'uniform float k; varying vec3 vN, vV; varying float vY; void main(){ float e = pow(abs(dot(vN, vV)), 1.5); gl_FragColor = vec4(vec3(.25,.9,.12)*e*k*(.35+.65*vY), 1.); }' }));
  m.position.y = (y0 + y1) / 2; scene.add(m); return m; }
const shaftTop = shaft(0.3, UP - 0.1, 0.35, 1.0);
// drifting motes in the fog
const motes = new THREE.Points(new THREE.BufferGeometry().setAttribute('position', new THREE.Float32BufferAttribute(Array.from({ length: 900 }, () => (R() - 0.5) * 16), 3)),
  new THREE.PointsMaterial({ color: 0x7dff40, size: 0.035, transparent: true, opacity: 0.6, blending: THREE.AdditiveBlending, depthWrite: false }));
scene.add(motes);
// drops falling in as the orb gathers
const drops = [];
for (let i = 0; i < 18; i++) { const m = new THREE.Mesh(new THREE.SphereGeometry(0.06 + R() * 0.07, 16, 12), new THREE.MeshBasicMaterial({ color: 0x55e81c, fog: false }));
  const d = V(R() * 2 - 1, R() * 1.6 - 0.3, R() * 2 - 1).normalize(); m.scale.setScalar(0.7); drops.push({ m, d, r0: 1.6 + R() * 2.2, t0: 0.4 + R() * 1.5, dur: 0.5 + R() * 0.6 }); scene.add(m); }

// ---------------------------------------------------------------- the logo (Press5elect's artwork, as-is; additive drops its black)
const logoTex = new THREE.TextureLoader().load('./logo.png', () => { window.ready = true; }); logoTex.colorSpace = THREE.SRGBColorSpace;
const logoMat = new THREE.MeshBasicMaterial({ map: logoTex, transparent: true, blending: THREE.AdditiveBlending, depthWrite: false, opacity: 0, fog: false });
const logo = new THREE.Mesh(new THREE.PlaneGeometry(4.5, 3.0), logoMat); scene.add(logo);
const flash = sprite(0); scene.add(flash);

// ---------------------------------------------------------------- four camera paths; each ends pulled back, front-on to the logo
const END = { p: V(0, 0.05, 6.6), l: V(0, 0.05, 0) };
const PATHS = {
  a: { name: 'Ascent', at: u => { const a = lerp(0.9, 0.15, u); const r = lerp(2.4, 4.6, u); return { p: V(Math.sin(a) * r, lerp(LO + 0.9, 0.1, u), Math.cos(a) * r), l: V(0, lerp(1.4, 0, u), 0) }; } },
  b: { name: 'Crown', at: u => { const a = lerp(-2.4, -0.3, u); const r = lerp(1.6, 4.4, u); return { p: V(Math.sin(a) * r, lerp(UP - 0.7, 0.6, u), Math.cos(a) * r), l: V(0, lerp(-1.6, 0, u), 0) }; } },
  c: { name: 'Sweep', at: u => { const a = lerp(2.6, -0.25, u); const r = lerp(6.2, 4.8, u); return { p: V(Math.sin(a) * r, lerp(1.2, 0.3, u) + Math.sin(u * 3.1) * 0.6, Math.cos(a) * r), l: V(0, 0, 0) }; } },
  d: { name: 'Approach', at: u => { const z = lerp(9.5, 2.0, sm(0, 0.8, u)) + sm(0.8, 1, u) * 2.2; return { p: V(lerp(-1.6, 0.4, u), lerp(-1.6, 0.2, u), z), l: V(0, lerp(0.3, 0, u), 0) }; } },
};
function camAt(path, t) {
  const u = Math.min(1, t / (T.flare + 0.3));
  const a = PATHS[path].at(sm(0, 1, u) * 0.7 + u * 0.3);
  const k = sm(T.flare - 0.3, T.logo + 0.7, t);
  cam.position.copy(a.p.lerp(END.p, k)); cam.lookAt(a.l.lerp(END.l, k));
}

const composer = new EffectComposer(renderer);
composer.addPass(new RenderPass(scene, cam));
const bloom = new UnrealBloomPass(new THREE.Vector2(W, H), 0.5, 0.5, 0.55); composer.addPass(bloom);
composer.addPass(new OutputPass());

window.renderFrame = (path, t) => {
  orbU.t.value = t;
  const grow = sm(T.orb, T.wake + 0.6, t) * (1 - sm(T.logo - 0.15, T.logo + 0.35, t));
  const flare = sm(T.flare, T.logo, t) * (1 - sm(T.logo + 0.05, T.logo + 0.8, t));
  const wake = sm(T.wake, T.wake + 1.2, t);
  const scene1 = 1 - sm(T.logo - 0.1, T.logo + 0.6, t);        // the machine dissolves into the flare
  orbU.grow.value = grow * (1 + 0.04 * Math.sin(t * 6.3)) * (1 + flare * 1.2);
  orbU.heat.value = 0.02 + flare * 1.4 + 0.1 * wake * (0.5 + 0.5 * Math.sin(t * 4.0));
  orb.visible = grow > 0.002;
  orb.scale.setScalar(0.55);
  halo.scale.setScalar(0.6 + grow * 2.4 + flare * 6); halo.material.opacity = Math.min(1, 0.1 + grow * 0.35 + flare);
  light.intensity = (grow * 22 + flare * 40) * scene1;
  camLight.intensity = 5 * wake * scene1;
  crownLight.intensity = wake * 30 * scene1;
  for (const p of pods) p.material.emissiveIntensity = wake * (0.45 + 0.2 * Math.sin(t * 9 + p.position.x * 4)) * scene1 + flare * 2;
  shaftTop.material.uniforms.k.value = wake * 0.12 * scene1;
  machine.visible = scene1 > 0.01;
  scene.fog.density = lerp(0.06, 0.16, sm(T.flare, T.logo + 0.4, t));
  scene.fog.color.copy(FOG).multiplyScalar(1 + flare * 3);
  motes.rotation.y = t * 0.05; motes.position.y = t * 0.08; motes.material.opacity = 0.6 * scene1;
  for (const d of drops) { const u = sm(d.t0, d.t0 + d.dur, t); d.m.position.copy(d.d).multiplyScalar(lerp(d.r0, 0.4, u)); d.m.visible = t > d.t0 - 0.3 && u < 0.97; }
  haze.scale.setScalar(16); haze.material.opacity = 0.13 * wake * scene1 + 0.18 * sm(T.logo, T.logo + 1, t) * (1 - sm(T.fade, T.end, t));
  flash.scale.setScalar(1 + flare * 24); flash.material.opacity = flare * 0.85;
  const lk = sm(T.logo - 0.05, T.logo + 0.9, t);
  logoMat.opacity = 0.9 * lk * (1 - sm(T.fade, T.end, t));
  logo.position.set(0, 0.05, lerp(-1.5, 0, sm(T.logo - 0.1, T.logo + 1.2, t)));
  logo.lookAt(cam.position);
  bloom.strength = 0.5 + flare * 0.9;
  camAt(path, t);
  camLight.position.copy(cam.position);
  logo.lookAt(cam.position);
  composer.render();
};
window.grab = () => renderer.domElement.toDataURL('image/png');
window.T = T;
window.PATHS = Object.keys(PATHS);
