'use strict';
// يدرّب نسخة صغيرة من عقل ليبيا (8 خلايا) ويكتب hardware/libya/libya.ino. التشغيل: node robot/hardware/build.js
const fs = require('node:fs'), path = require('node:path');
const { Brain } = require('../brain.js');
const { INTENTS } = require('../data.js');
const { EPOCHS, MIN_PROB, MIN_FAMILIAR, buildExamples } = require('../robot.js');

const brain = new Brain(buildExamples(), { hidden: 8 });
while (brain.epoch < EPOCHS) brain.trainEpoch();

const hash = feature => {
  let h = 2166136261;
  for (let i = 0; i < feature.length; i++)
    for (const b of [feature.charCodeAt(i) & 255, feature.charCodeAt(i) >> 8]) h = Math.imul(h ^ b, 16777619) >>> 0;
  return h;
};
const vocab = [...brain.vocab].map(([f, i]) => ({ h: hash(f), i })).sort((a, b) => a.h - b.h);
if (new Set(vocab.map(v => v.h)).size !== vocab.length) throw new Error('hash collision');

const H = brain.hidden, K = brain.labels.length;
const scale = brain.W1.reduce((m, v) => Math.max(m, Math.abs(v)), 0) / 127;
const hashes = Buffer.alloc(vocab.length * 4), w1 = Buffer.alloc(vocab.length * H);
vocab.forEach((v, n) => {
  hashes.writeUInt32LE(v.h, n * 4);
  for (let j = 0; j < H; j++) w1.writeInt8(Math.round(brain.W1[v.i * H + j] / scale), n * H + j);
});

// ردود تختلف على الجهاز: لا صفحة ولا ساعة فيه
const BOARD = {
  who: ['أنا ليبيا، روبوتة صغيرة عقلي شبكة عصبية داخل هذه الشريحة.'],
  can: ['نعرف قوانين الخماسي والخطط والتمارين، ونحكي نكت، ونحرك ذراعيّ.'],
  how_ai: ['نقسّم كلامك إلى مقاطع، تمر على 8 خلايا، ويطلع احتمال لكل موضوع. النقط تحت وجهي هي خلاياي.'],
  insult: ['معاك حق، عقلي صغير. زيدني أمثلة ونتحسن.'],
  unknown: ['هذه ما نعرفهاش.', 'خارج معرفتي توا.'],
  clock: ['ما عنديش ساعة في جسمي توا.'],
  date: ['ما عنديش تقويم في جسمي توا.'],
};
const MOOD = { greet: 'HAPPY', fine: 'HAPPY', joke: 'HAPPY', thanks: 'HAPPY', praise: 'HAPPY', bye: 'HAPPY', insult: 'SAD', unknown: 'PUZZLED', clock: 'PUZZLED', date: 'PUZZLED' };
const WAVE = ['greet', 'bye'];
const q = JSON.stringify, f = x => { const s = String(+x.toPrecision(6)); return (/[.e]/.test(s) ? s : s + '.0') + 'f'; };
const chunks = b => b.toString('base64').match(/.{1,120}/g).map(s => `  "${s}"`).join('\n');
const topics = brain.labels.map(id => {
  const it = INTENTS.find(i => i.id === id), replies = BOARD[id] || it.replies;
  if (!replies.length || replies.length > 3) throw new Error(`${id}: من رد إلى 3 ردود`);
  return `  {${q(id)}, ${q(it.name)}, ${MOOD[id] || 'CALM'}, ${WAVE.includes(id)}, {${replies.map(q).join(', ')}}},`;
});
const model = `const int VOCAB = ${vocab.length}, HIDDEN = ${H}, TOPICS = ${K}, UNKNOWN = ${brain.labels.indexOf('unknown')};
const float W1_SCALE = ${f(scale)}, MIN_PROB = ${f(MIN_PROB)}, MIN_FAMILIAR = ${f(MIN_FAMILIAR)};
const Topic topics[TOPICS] = {
${topics.join('\n')}
};
const float BIAS1[HIDDEN] = {${[...brain.b1].map(f).join(', ')}};
const float BIAS2[TOPICS] = {${[...brain.b2].map(f).join(', ')}};
const float W2[HIDDEN][TOPICS] = {
${Array.from({ length: H }, (_, j) => '  {' + [...brain.W2.slice(j * K, j * K + K)].map(f).join(', ') + '},').join('\n')}
};
const char HASH64[] =
${chunks(hashes)};
const char W64[] =
${chunks(w1)};`;
const out = fs.readFileSync(path.join(__dirname, 'template.ino'), 'utf8').replace('/*MODEL*/', () => model);
fs.writeFileSync(path.join(__dirname, 'libya/libya.ino'), out);
console.log(`libya.ino: ${(Buffer.byteLength(out) / 1024).toFixed(0)} KB، ${brain.size} وزن`);
module.exports = { brain };
