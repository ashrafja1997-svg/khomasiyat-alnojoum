'use strict';
// يترجم كود الشريحة على الكمبيوتر ويقارنه بنسخة JavaScript. التشغيل: node robot/hardware/test.js (يحتاج g++)
const { execFileSync } = require('node:child_process');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path'), assert = require('node:assert/strict');
const { brain } = require('./build.js');
const { INTENTS } = require('../data.js');
const { answer } = require('../robot.js');
const exe = path.join(fs.mkdtempSync(path.join(os.tmpdir(), 'libya-')), 'host');
execFileSync('g++', ['-std=c++17', '-Wall', '-Wextra', '-fsanitize=address,undefined', '-x', 'c++', '-I', path.join(__dirname, 'test'), path.join(__dirname, 'test/host.cpp'), '-o', exe], { stdio: 'inherit' });
const lines = [...INTENTS.flatMap(i => i.examples), 'انتي ذكية هلبا', 'من انتي', 'أهلاااا يا ليبيا!!', 'قداش طول الملعب؟', 'كيف نطبخ المكرونة', 'qwerty zzz', '؟؟؟', '', 'شُكْرًا', 'HELLO', 'نبي خطة باش نفوز', 'كم ٥ لاعبين', '😀 مرحبا', 'ا'.repeat(900), 'كلمة '.repeat(200)];
const got = execFileSync(exe, { input: lines.join('\n') + '\n' }).toString().trim().split('\n');
assert.equal(got.length, lines.length);
let same = 0;
lines.forEach((l, i) => { const want = answer(brain, l).label; if (got[i].startsWith(want + ' ')) same++; else console.log('اختلاف:', l.slice(0, 40), '|', want, '|', got[i]); });
console.log(`الشريحة تطابق JavaScript في ${same}/${lines.length}`);
assert.equal(same, lines.length);
