'use strict';
// يجمع العقل والبيانات: تجهيز الأمثلة، الحساب، واختيار الرد
if (typeof module !== 'undefined') {
  Object.assign(globalThis, require('./brain.js'), require('./data.js'));
}
const EPOCHS = 80, MIN_PROB = 0.4, MIN_FAMILIAR = 0.5;

// lessons: [{ say, reply }] دروس المستخدم. نفس الرد = نفس الموضوع
function buildExamples(lessons = []) {
  const taught = new Set(lessons.map(l => normalize(l.say)));
  const examples = [];
  for (const it of INTENTS)
    for (const text of it.examples)
      if (!taught.has(normalize(text))) examples.push({ text, label: it.id });
  // الدرس جملة واحدة، فنكررها كي لا تضيع بين الأمثلة الأصلية
  for (const l of lessons)
    for (let i = 0; i < 8; i++) examples.push({ text: l.say, label: 'lesson:' + l.reply });
  return examples;
}

// آلة حاسبة صغيرة، بدون eval. ترجع null إذا لم يكن الكلام عملية حسابية
function calculate(text) {
  if (/^\s*\d(-\d){1,3}\s*$/.test(text) && !text.includes(' ')) return null; // تشكيلة مثل 1-2-1
  let s = String(text).replace(/[٠-٩]/g, d => '٠١٢٣٤٥٦٧٨٩'.indexOf(d)).replace(/٫/g, '.')
    .replace(/زائد|زايد/g, '+').replace(/ناقص/g, '-').replace(/ضرب(\s+في)?/g, '*')
    .replace(/(تقسيم|مقسوم|قسمة)(\s+على)?/g, '/')
    .replace(/(\d)\s*في\s*(?=[\d(])/g, '$1*').replace(/(\d)\s*على\s*(?=[\d(])/g, '$1/')
    .replace(/[×xX]/g, '*').replace(/÷/g, '/').replace(/[−–]/g, '-')
    .replace(/^\s*(احسبلي|احسب|كم يساوي|كم ناتج|ناتج|كم|قداش|شن يساوي)\s*/, '')
    .replace(/(يساوي(\s+كم)?|=)?\s*[؟?=]*\s*$/, '');
  if (!/^[\d\s.+\-*/()]+$/.test(s) || !/\d[\s)]*[+\-*/]/.test(s)) return null;
  const t = s.match(/\d+(?:\.\d+)?|\.\d+|[-+*/()]/g) || [];
  if (t.join('') !== s.replace(/\s/g, '')) return null;
  let i = 0;
  const atom = () => {
    if (t[i] === '-') { i++; return -atom(); }
    if (t[i] === '(') { i++; const v = sum(); if (t[i++] !== ')') throw 0; return v; }
    if (!/\d/.test(t[i] || '')) throw 0;
    return Number(t[i++]);
  };
  const product = () => {
    let v = atom();
    while (t[i] === '*' || t[i] === '/') v = t[i++] === '*' ? v * atom() : v / atom();
    return v;
  };
  const sum = () => {
    let v = product();
    while (t[i] === '+' || t[i] === '-') v = t[i++] === '+' ? v + product() : v - product();
    return v;
  };
  try {
    const v = sum();
    if (i !== t.length) return null;
    return Number.isFinite(v) ? `الناتج ${Number(v.toPrecision(12))}` : 'القسمة على صفر ما تصحش، حتى عند الروبوتات.';
  } catch { return null; }
}

// وجهها وحركتها لهذا الموضوع؛ lessons فيها ما اختاره المستخدم لدروسه
function gestureOf(label, lessons = []) {
  const from = label.startsWith('lesson:') ? lessons.filter(l => l.reply === label.slice(7)).pop() : INTENTS.find(i => i.id === label);
  return { mood: from?.mood || '', move: from?.move || '', body: !!from?.body };
}

const labelName = label => label.startsWith('lesson:') ? 'درس منك' : INTENTS.find(i => i.id === label).name;

function answer(brain, text, { now = new Date(), pick = Math.random } = {}) {
  const math = calculate(text);
  if (math) return { reply: math, label: 'math', thought: null };
  const thought = brain.think(text);
  const best = thought.ranked[0];
  const sure = best.prob >= MIN_PROB && thought.familiarity >= MIN_FAMILIAR;
  const label = sure ? best.label : 'unknown';
  if (label.startsWith('lesson:')) return { reply: label.slice(7), label, thought };
  const intent = INTENTS.find(i => i.id === label);
  let reply;
  if (intent.action === 'clock') reply = 'الساعة توا ' + now.toLocaleTimeString('ar-LY', { hour: 'numeric', minute: '2-digit' });
  else if (intent.action === 'date') reply = 'اليوم ' + now.toLocaleDateString('ar-LY', { weekday: 'long', day: 'numeric', month: 'long', year: 'numeric' });
  else reply = intent.replies[Math.floor(pick() * intent.replies.length)];
  return { reply, label, thought };
}

if (typeof module !== 'undefined') module.exports = { EPOCHS, MIN_PROB, MIN_FAMILIAR, buildExamples, calculate, answer, labelName, gestureOf };
