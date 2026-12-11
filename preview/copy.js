/* PROPOSED shorter copy: replaces the long help paragraphs of the original page. */
(function () {
'use strict';
var MAP = [
  ['How well the room held up', 'Room conditions between bedtime and wake time.'],
  ['Sends the readings above', 'Sends readings (no personal info) to Groq or Claude. Runs on your first visit after wake time.'],
  ['Warns here when CO2', 'CO2 above 1200 ppm or heat above 26 \u00b0C. No beeps between bedtime and wake time.'],
  ['With the sleep schedule on', 'Fades up 20 min before wake time.']
];
[].forEach.call(document.querySelectorAll('.m'), function (e) {
  var t = e.textContent.trim();
  for (var i = 0; i < MAP.length; i++) if (t.indexOf(MAP[i][0]) === 0) { e.textContent = MAP[i][1]; break; }
});
})();
