// Fidget enclosure (2x2 rotated variant) — Replicad parametric model.
// Port of ../fidget-2x2r-nb2.sculta. All units mm, assembled coordinates:
// bottom z0-16, mid z16-20, top z20-23. Exploded export offsets mid +6, top +13
// (same as the Sculta scene) and includes component placeholders.
import { writeFileSync, mkdirSync } from "node:fs";
import opencascade from "replicad-opencascadejs";
import {
  setOC, draw, drawRectangle, makeCylinder, loft, compoundShapes, measureVolume,
} from "replicad";

setOC(await opencascade());

// ---------- parameters (edit here when real measurements arrive) ----------
const L = 84, W = 44;               // outer footprint
const CHAMFER = 4;                  // vertical corner chamfer leg
const WALL = 2;                     // bottom shell wall / floor thickness
const H_BOT = 16;                   // bottom case height
const H_MID = 4;                    // middle plate thickness (z16-20), flat top (no OLED pocket, supportless)
const H_TOP = 5.2;                  // top cover thickness (z20-25.2), +2.2 for 5mm OLED 2026-12-31
const KEY_PLATE_T = 1.5;            // MX plate-mount section thickness

const SCREW_XY = [[-38, -17], [-38, 17], [38, -17], [38, 17]];
const BOSS_R = 2.6, PILOT_R = 1.6; // M3 self-tap boss / pilot hole, dia 3.2 (was 3.4) 2026-12-31
const CLEAR_R = 1.8;                // M3 clearance hole (mid + top), dia 3.6 (was 3.8) 2026-12-31

const KEY_X = [-26, -6.95], KEY_Y = [-9.525, 9.525]; // 19.05 pitch
const MX_HOLE = 14.6; // was 15, tightened 2026-12-31                 // widened 1mm after print test 2026-12-30                 // switch hole in top plate
const MID_KEY_CUT = 16;             // switch/pin clearance in mid plate

// Component allowances (oversized estimates, pending caliper measurements)
const HOLDER = { l: 50, w: 13, h: 13, cx: -14, cy: 7.2 }; // measured 2026-12-29   // x2, AAA single
const BOARD  = { l: 18.5, w: 34, t: 4, cx: 26, cy: 0, z: 8 }; // on 6mm geta rails // UIAPduino rotated
const OLED   = { l: 13, w: 39, t: 5, cx: 26, cy: 0 };         // 128x32 module rotated, measured 2026-12-29
const BUZZER = { r: 6, h: 5, cx: 26, cy: 0, z: 12.5 };           // above board

const USB_NOTCH = { w: 10, cx: 26, z0: 6 };  // side notch in +y wall, open at top
const OLED_WINDOW = { w: 11, d: 28, cx: 25 }; // +1mm, shifted +1 x (was 2mm low) 2026-12-30 // display ~25x9 measured, oversized
const OLED_RECESS = { w: 14, d: 40, depth: 5.0, cx: 26 }; // from top underside, 0.2 lip
const PIN_HOLE = { w: 11, d: 6, cx: 26, cy: -18 };        // OLED pin header escape

// Press posts: 3x6 tip/shaft flaring to 6x9 at mid top face.
// Tip z replicates the Sculta loft (board top is z6, so 0.8 press overlap
// against the placeholder — revisit once board seating height is measured).
const POST_XY = [[19, -10], [33, -10], [19, 13.5], [33, 13.5]];
const POST_TIP_Z = 11.2, POST_FLARE_Z = 17; // flare runs POST_FLARE_Z..mid top

const Z_MID = H_BOT, Z_TOP = H_BOT + H_MID; // 16, 20

// ---------- helpers ----------
function chamferedRect(l, w, c) {
  const x = l / 2, y = w / 2;
  return draw([-x + c, -y])
    .lineTo([x - c, -y]).lineTo([x, -y + c]).lineTo([x, y - c])
    .lineTo([x - c, y]).lineTo([-x + c, y]).lineTo([-x, y - c])
    .lineTo([-x, -y + c]).close();
}
const plate = (l, w, c, z0, h) =>
  chamferedRect(l, w, c).sketchOnPlane("XY", z0).extrude(h);
const boxAt = (w, d, h, cx, cy, z0) =>
  drawRectangle(w, d).translate(cx, cy).sketchOnPlane("XY", z0).extrude(h);
const cylAt = (r, h, cx, cy, z0) => makeCylinder(r, h, [cx, cy, z0], [0, 0, 1]);
const fuseAll = (shape, parts) => parts.reduce((s, p) => s.fuse(p), shape);
const cutAll = (shape, parts) => parts.reduce((s, p) => s.cut(p), shape);

// ---------- bottom ----------
function buildBottom() {
  let s = plate(L, W, CHAMFER, 0, H_BOT);
  // shell: uniform WALL, open top. Inner chamfer leg keeps wall uniform
  // across the chamfer plane.
  const innerChamfer = CHAMFER - 2 * WALL + 2 * WALL * Math.SQRT2;
  s = s.cut(plate(L - 2 * WALL, W - 2 * WALL, innerChamfer, WALL, H_BOT));
  // USB-C side notch (open at top, closed by mid plate)
  s = s.cut(boxAt(USB_NOTCH.w, 6, H_BOT - USB_NOTCH.z0 + 2,
                  USB_NOTCH.cx, W / 2, USB_NOTCH.z0));
  const ribs = [
    boxAt(HOLDER.l - 2, 1.4, 6.1, HOLDER.cx, 0, WALL - 0.1),            // holder divider
    ...[-40.5, 12.5].flatMap(x => [-HOLDER.cy, HOLDER.cy].map(y =>
      boxAt(2, HOLDER.w, 6.1, x, y, WALL - 0.1))),                  // holder stoppers
    boxAt(2, 34, 7.1, 15.5, 0, WALL - 0.1),                         // board partition
    boxAt(2, 30, 6.1, 20, 0, WALL - 0.1), boxAt(2, 30, 6.1, 32, 0, WALL - 0.1), // board geta rails +6mm
    ...SCREW_XY.map(([x, y]) => cylAt(BOSS_R, H_BOT, x, y, 0)),     // screw bosses
  ];
  s = fuseAll(s, ribs);
  s = cutAll(s, SCREW_XY.map(([x, y]) => cylAt(PILOT_R, H_BOT + 2, x, y, -1)));
  return s;
}

// ---------- mid ----------
function pressPost(cx, cy) {
  const wire = (w, d, z) =>
    drawRectangle(w, d).translate(cx, cy).sketchOnPlane("XY", z).wire;
  return loft([
    wire(3, 6, POST_TIP_Z),
    wire(3, 6, POST_FLARE_Z),
    wire(6, 9, Z_MID + H_MID),
  ], { ruled: true });
}
function buildMid() {
  let s = plate(L, W, CHAMFER, Z_MID, H_MID);
  s = fuseAll(s, POST_XY.map(([x, y]) => pressPost(x, y)));
  const cuts = [
    ...KEY_X.flatMap(x => KEY_Y.map(y =>
      boxAt(MID_KEY_CUT, MID_KEY_CUT, H_MID + 2, x, y, Z_MID - 1))),
    ...SCREW_XY.map(([x, y]) => cylAt(CLEAR_R, H_MID + 2, x, y, Z_MID - 1)),
    boxAt(PIN_HOLE.w, PIN_HOLE.d, H_MID + 2, PIN_HOLE.cx, PIN_HOLE.cy, Z_MID - 1),
    cylAt(BUZZER.r + 0.5, 2, BUZZER.cx, BUZZER.cy, Z_MID - 0.5), // buzzer pocket in mid underside
  ];
  return cutAll(s, cuts);
}

// ---------- top ----------
function buildTop() {
  let s = plate(L, W, CHAMFER, Z_TOP, H_TOP);
  const cuts = [
    // key plate recess from underside, leaving KEY_PLATE_T
    boxAt(40, 40, H_TOP - KEY_PLATE_T + 0.5, -15, 0, Z_TOP - 0.5),
    ...KEY_X.flatMap(x => KEY_Y.map(y =>
      boxAt(MX_HOLE, MX_HOLE, H_TOP + 2, x, y, Z_TOP - 1))),
    boxAt(OLED_WINDOW.w, OLED_WINDOW.d, H_TOP + 2, OLED_WINDOW.cx, 0, Z_TOP - 1),
    boxAt(OLED_RECESS.w, OLED_RECESS.d, OLED_RECESS.depth, OLED_RECESS.cx, 0, Z_TOP),
    ...SCREW_XY.map(([x, y]) => cylAt(CLEAR_R, H_TOP + 2, x, y, Z_TOP - 1)),
  ];
  return cutAll(s, cuts);
}

// ---------- placeholders (exploded view only) ----------
function placeholders() {
  return [
    boxAt(HOLDER.l, HOLDER.w, HOLDER.h, HOLDER.cx, -HOLDER.cy, WALL),
    boxAt(HOLDER.l, HOLDER.w, HOLDER.h, HOLDER.cx, HOLDER.cy, WALL),
    boxAt(BOARD.l, BOARD.w, BOARD.t, BOARD.cx, BOARD.cy, BOARD.z),
    cylAt(BUZZER.r, BUZZER.h, BUZZER.cx, BUZZER.cy, BUZZER.z),
    boxAt(OLED.l, OLED.w, OLED.t, OLED.cx, OLED.cy, Z_TOP + 13 - 2), // flush w/ exploded top
    ...KEY_X.flatMap(x => KEY_Y.map(y => boxAt(14, 14, 6, x, y, 28.5))),
  ];
}

// ---------- export + verify ----------
mkdirSync(new URL("./out", import.meta.url), { recursive: true });
const parts = { bottom: buildBottom(), mid: buildMid(), top: buildTop() };

async function save(name, blob) {
  const buf = Buffer.from(await blob.arrayBuffer());
  writeFileSync(new URL(`./out/${name}`, import.meta.url), buf);
  console.log(`wrote out/${name} (${buf.length} bytes)`);
}

function check(name, shape) {
  const bb = shape.boundingBox.bounds;
  const mesh = shape.mesh({ tolerance: 0.05, angularTolerance: 0.3 });
  // watertight: every welded edge shared by exactly 2 triangles
  const key = i => [0, 1, 2].map(k =>
    Math.round(mesh.vertices[3 * i + k] * 1e4)).join(",");
  const edges = new Map();
  for (let t = 0; t < mesh.triangles.length; t += 3) {
    const v = [0, 1, 2].map(k => key(mesh.triangles[t + k]));
    for (const [a, b] of [[v[0], v[1]], [v[1], v[2]], [v[2], v[0]]]) {
      const e = a < b ? `${a}|${b}` : `${b}|${a}`;
      edges.set(e, (edges.get(e) || 0) + 1);
    }
  }
  const bad = [...edges.values()].filter(n => n !== 2).length;
  console.log(
    `${name}: bbox [${bb[0].map(n => n.toFixed(2))}]..[${bb[1].map(n => n.toFixed(2))}]` +
    ` size ${bb[1].map((n, i) => (n - bb[0][i]).toFixed(2)).join("x")}` +
    ` volume ${measureVolume(shape).toFixed(1)}mm3 tris ${mesh.triangles.length / 3}` +
    ` nonmanifoldEdges ${bad}`);
  return bad;
}

let failures = 0;
for (const [name, shape] of Object.entries(parts)) {
  failures += check(name, shape);
  await save(`${name}.stl`, shape.blobSTL({ binary: true }));
  await save(`${name}.step`, shape.blobSTEP());
}
const exploded = compoundShapes([
  parts.bottom.clone(),
  parts.mid.clone().translate([0, 0, 6]),
  parts.top.clone().translate([0, 0, 13]),
  ...placeholders(),
]);
check("exploded(+placeholders)", exploded);
await save("exploded.stl", exploded.blobSTL({ binary: true }));
console.log(failures === 0 ? "ALL PARTS WATERTIGHT" : `WARNING: ${failures} bad edges`);
