'use strict';
// التشغيل: node robot/test.js
const assert = require('node:assert/strict');
const { Brain } = require('./brain.js');
const { INTENTS, MOODS, MOVES } = require('./data.js');
const { EPOCHS, buildExamples, calculate, answer, gestureOf } = require('./robot.js');
const train = lessons => { const b = new Brain(buildExamples(lessons)); let loss; while (b.epoch < EPOCHS) loss = b.trainEpoch(); return { b, loss }; };

// 1) صحة الانتشار الخلفي: نقارنه بالمشتقة العددية
{
  const b = new Brain(buildExamples()), { x, y } = b.data[20], g = b.gradients(x, y), e = 1e-5;
  const K = b.labels.length, numeric = (arr, i) => {
    const v = arr[i]; arr[i] = v + e; const up = b.gradients(x, y).loss;
    arr[i] = v - e; const down = b.gradients(x, y).loss; arr[i] = v; return (up - down) / (2 * e);
  };
  for (const j of [0, 5, 23]) {
    assert.ok(Math.abs(numeric(b.W1, x[1] * b.hidden + j) - g.dHid[j] * g.scale) < 1e-6);
    assert.ok(Math.abs(numeric(b.W2, j * K + 3) - g.dOut[3] * g.h[j]) < 1e-6);
  }
}

// 2) جمل لم يرها في التدريب
const t0 = performance.now(), { b, loss } = train(), ms = performance.now() - t0;
const unseen = [
  ['سلام عليكم يا ليبيا', 'greet'], ['مساء النور', 'greet'], ['كيف حالك اليوم', 'how'], ['شن اخبارك يا صاحبي', 'how'],
  ['انا بخير الحمد لله', 'fine'], ['قولي شن اسمك', 'who'], ['انت انسان ولا روبوت', 'who'], ['شن تقدر تديرلي', 'can'],
  ['اشرحلي كيف تفكر', 'how_ai'], ['كيف يشتغل الذكاء الاصطناعي', 'how_ai'], ['كم لاعب يلعب في الخماسي', 'players'],
  ['قداش عدد اللاعبين في الفريق', 'players'], ['كم دقيقة تستمر المباراة', 'time_match'], ['هل فيه تسلل في الصالات', 'offside'],
  ['كم خطأ مسموح في الشوط', 'fouls'], ['قداش مسافة ضربة الجزاء', 'fouls'], ['قداش طول الملعب', 'pitch'], ['شن مقاس الكرة', 'pitch'],
  ['نبي خطة باش نفوز', 'tactics'], ['شن افضل تشكيلة للخماسي', 'tactics'], ['تمارين لتحسين التسديد', 'training'],
  ['احكي نكتة ثانية', 'joke'], ['قولي كم الساعة توا', 'clock'], ['شن تاريخ اليوم', 'date'], ['شكرا هلبا', 'thanks'],
  ['انت ذكي هلبا', 'praise'], ['انتي ذكية هلبا', 'praise'], ['انتي منو', 'who'], ['شن هو اسمك انتي', 'who'], ['ردك مش صحيح', 'insult'], ['باي نشوفك غدوة', 'bye'],
  ['ممكن ترفعي يدك اليمنى', 'right'], ['حرك يدك اليمنى توا', 'right'], ['يدك اليسرى ارفعيها', 'left'], ['ارفعي يديك الزوز فوق', 'both'], ['نزليهم يديك', 'down'],
  ['لوحي بيدك يا ليبيا', 'wave'], ['ارقصي معاي', 'dance'], ['ابتسمي شوية', 'be_happy'], ['اعملي روحك حزينة', 'be_sad'], ['اغضبي توا', 'be_angry'], ['اعملي روحك متفاجئة', 'be_surprised'],
  ['ارقدي شوية', 'be_sleepy'], ['انا نحبك', 'love'], ['انا حزين هلبا', 'feel_sad'], ['انا فرحان اليوم', 'feel_happy'], ['معصب من خوي', 'feel_angry'], ['خايف شوية', 'feel_scared'], ['تعبان اليوم', 'feel_tired'],
  ['please raise your right hand', 'right'], ['levanta la mano izquierda por favor', 'left'],
  ['ما هي عاصمة ايطاليا', 'unknown'], ['كيف نطبخ المكرونة', 'unknown'], ['بكم سعر الحديد', 'unknown'], ['من كتب هذه الرواية', 'unknown'],
  ['زقزق العصفور فوق الشجرة', 'unknown'], ['qwerty zzz', 'unknown'], ['؟؟؟', 'unknown'], ['وين نلقى صيدلية قريبة', 'unknown'],
];
const wrong = unseen.map(([q, want]) => ({ q, want, got: answer(b, q) })).filter(r => r.got.label !== r.want);
for (const w of wrong) console.log('  خطأ:', w.q, '| المطلوب', w.want, '| الناتج', w.got.label, w.got.thought.ranked[0], w.got.thought.familiarity.toFixed(2));
console.log(`${b.size} وزن، خطأ التدريب ${loss.toFixed(3)}، ${ms.toFixed(0)}ms، جمل جديدة: ${unseen.length - wrong.length}/${unseen.length}`);
assert.ok(wrong.length <= unseen.length * 0.15);

// 3) التعلم من المستخدم، بدون نسيان القديم
{
  const { b: b2 } = train([{ say: 'من هو كابتن فريقنا', reply: 'سالم' }, { say: 'ما هي عاصمة فرنسا', reply: 'باريس' }, { say: 'مرحبا', reply: 'يا مرحب' }]);
  assert.equal(answer(b2, 'من هو كابتن فريقنا؟').reply, 'سالم');
  assert.equal(answer(b2, 'منو كابتن الفريق').reply, 'سالم');
  assert.equal(answer(b2, 'ما هي عاصمة فرنسا').reply, 'باريس');
  assert.equal(answer(b2, 'مرحبا').reply, 'يا مرحب');
  assert.equal(answer(b2, 'احكيلي نكتة').label, 'joke');
  assert.equal(answer(b2, 'كم مدة المباراة').label, 'time_match');
}

for (const i of INTENTS) { assert.ok(!i.mood || MOODS[i.mood], i.id); assert.ok(!i.move || MOVES[i.move], i.id); }
assert.deepEqual(gestureOf('right'), { mood: 'happy', move: 'right', body: true });
assert.equal(gestureOf('lesson:سالم', [{ say: 'x', reply: 'سالم', move: 'dance' }]).move, 'dance');

// 4) الحساب
for (const [q, want] of [['5+3', '8'], ['كم ٧ × ٨؟', '56'], ['احسب 10 على 4', '2.5'], ['2+3*4', '14'], ['(2+3)*4 =', '20'], ['12 ناقص 20', '-8'], ['0.1+0.2', '0.3'], ['6 ضرب في 7 يساوي كم', '42'], ['-5+2', '-3']])
  assert.equal(calculate(q), 'الناتج ' + want, q);
for (const q of ['خطة 1-2-1 يا ليبيا', '1-2-1', 'كم لاعب', '5', '5+', '1.2.3+4', '']) assert.equal(calculate(q), null, q);
assert.match(calculate('4/0'), /صفر/);
console.log('كل الاختبارات نجحت');
{
  const { buildTurns } = require('./talk.js');
  assert.match(buildTurns([{ text: "x", me: true }], [], "ترقص")[0].content, /ترقص\)$/);
  const t = buildTurns([{ text: 'أهلا' }, { text: 'hi', me: true }, { text: 'hey' }, { text: 'hola', me: true }], [{ say: 'a', reply: 'b' }]);
  assert.deepEqual(t.map(x => x.role), ['user', 'assistant', 'user']);
  assert.ok(t[0].content.endsWith('hi') && t[0].content.includes('"reply":"b"') && t[2].content === 'hola');
  console.log('المحادثة الذكية: ترتيب الحوار سليم');
}
