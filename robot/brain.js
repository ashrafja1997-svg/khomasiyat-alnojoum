'use strict';
// عقل الروبوت: شبكة عصبية مكتوبة من الصفر، بدون أي مكتبة.
// النص ← ملامح (كلمات ومقاطع من 3 حروف) ← طبقة مخفية (tanh) ← احتمال لكل موضوع (softmax)

// أرقام ثابتة البذرة: نفس البيانات تعطي نفس العقل كل مرة
function makeRng(seed) {
  return () => {
    seed = (seed + 0x6d2b79f5) | 0;
    let t = Math.imul(seed ^ (seed >>> 15), 1 | seed);
    t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t;
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
}

// توحيد الكتابة: حذف التشكيل، وتوحيد الألف والياء والتاء المربوطة، والأرقام العربية
function normalize(text) {
  return String(text).toLowerCase()
    .replace(/[\u064b-\u065f\u0670\u0640]/g, '')
    .replace(/[أإآٱ]/g, 'ا').replace(/ى/g, 'ي').replace(/ة/g, 'ه')
    .replace(/[٠-٩]/g, d => '٠١٢٣٤٥٦٧٨٩'.indexOf(d))
    .replace(/[^\p{L}\p{N}]+/gu, ' ')
    .replace(/(\p{L})\1{2,}/gu, '$1')
    .trim();
}

const wordsOf = text => normalize(text).split(' ').filter(Boolean)
  .map(w => (w.length > 4 && w.startsWith('ال') ? w.slice(2) : w));

function gramsOf(word) {
  const s = `^${word}$`, out = [];
  for (let i = 0; i + 3 <= s.length; i++) out.push(s.slice(i, i + 3));
  return out;
}

const featuresOf = text => [...new Set(wordsOf(text).flatMap(w => ['w:' + w, ...gramsOf(w)]))];

class Brain {
  // examples: [{ text, label }]
  constructor(examples, { hidden = 24, seed = 7 } = {}) {
    this.rng = makeRng(seed);
    this.hidden = hidden;
    this.labels = [...new Set(examples.map(e => e.label))];
    this.vocab = new Map();
    for (const e of examples)
      for (const f of featuresOf(e.text))
        if (!this.vocab.has(f)) this.vocab.set(f, this.vocab.size);

    const random = (n, scale) => Float64Array.from({ length: n }, () => (this.rng() * 2 - 1) * scale);
    this.W1 = random(this.vocab.size * hidden, 0.5);        // ملامح ← مخفية
    this.b1 = new Float64Array(hidden);
    this.W2 = random(hidden * this.labels.length, 0.3);     // مخفية ← مواضيع
    this.b2 = new Float64Array(this.labels.length);
    this.data = examples.map(e => ({ x: this.encode(e.text), y: this.labels.indexOf(e.label) }));
    this.epoch = 0;
  }

  get size() { return this.W1.length + this.b1.length + this.W2.length + this.b2.length; }

  encode(text) {
    return featuresOf(text).map(f => this.vocab.get(f)).filter(i => i !== undefined);
  }

  // كم من كلام المستخدم مألوف للروبوت؟ (0 إلى 1)
  familiarity(text) {
    const words = wordsOf(text);
    if (!words.length) return 0;
    const known = words.map(w => {
      if (this.vocab.has('w:' + w)) return 1;
      const g = gramsOf(w);
      return g.length ? g.filter(x => this.vocab.has(x)).length / g.length : 0;
    });
    return known.reduce((a, b) => a + b, 0) / words.length;
  }

  forward(x) {
    const H = this.hidden, K = this.labels.length;
    const scale = x.length ? 1 / Math.sqrt(x.length) : 0;
    const h = new Float64Array(H), p = new Float64Array(K);
    for (let j = 0; j < H; j++) {
      let sum = 0;
      for (const i of x) sum += this.W1[i * H + j];
      h[j] = Math.tanh(sum * scale + this.b1[j]);
    }
    let max = -Infinity;
    for (let k = 0; k < K; k++) {
      p[k] = this.b2[k];
      for (let j = 0; j < H; j++) p[k] += h[j] * this.W2[j * K + k];
      if (p[k] > max) max = p[k];
    }
    let total = 0;
    for (let k = 0; k < K; k++) total += (p[k] = Math.exp(p[k] - max));
    for (let k = 0; k < K; k++) p[k] /= total;
    return { h, p, scale };
  }

  // الانتشار الخلفي: نحسب نصيب كل وزن من الخطأ
  gradients(x, y) {
    const H = this.hidden, K = this.labels.length;
    const { h, p, scale } = this.forward(x);
    const dOut = p.slice();
    dOut[y] -= 1;
    const dHid = new Float64Array(H);
    for (let j = 0; j < H; j++) {
      let sum = 0;
      for (let k = 0; k < K; k++) sum += dOut[k] * this.W2[j * K + k];
      dHid[j] = sum * (1 - h[j] * h[j]);
    }
    return { h, dOut, dHid, scale, loss: -Math.log(p[y] + 1e-12) };
  }

  // دورة تدريب واحدة على كل الأمثلة، وترجع متوسط الخطأ
  trainEpoch(rate = 0.12, drop = 0.25) {
    const H = this.hidden, K = this.labels.length, order = this.data.map((_, i) => i);
    for (let i = order.length - 1; i > 0; i--) {
      const j = Math.floor(this.rng() * (i + 1));
      [order[i], order[j]] = [order[j], order[i]];
    }
    let loss = 0;
    for (const n of order) {
      const { x, y } = this.data[n];
      // نخفي بعض الملامح عشوائيًا كي لا يحفظ الجمل حرفيًا
      const seen = x.filter(() => this.rng() >= drop);
      const g = this.gradients(seen, y);
      loss += g.loss;
      for (let j = 0; j < H; j++) {
        for (let k = 0; k < K; k++) this.W2[j * K + k] -= rate * g.dOut[k] * g.h[j];
        for (const i of seen) this.W1[i * H + j] -= rate * g.dHid[j] * g.scale;
        this.b1[j] -= rate * g.dHid[j];
      }
      for (let k = 0; k < K; k++) this.b2[k] -= rate * g.dOut[k];
    }
    this.epoch++;
    return loss / order.length;
  }

  think(text) {
    const { h, p } = this.forward(this.encode(text));
    const ranked = [...p].map((prob, k) => ({ label: this.labels[k], prob })).sort((a, b) => b.prob - a.prob);
    return { ranked, neurons: [...h], familiarity: this.familiarity(text) };
  }
}

if (typeof module !== 'undefined') module.exports = { Brain, normalize, wordsOf };
