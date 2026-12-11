/* PROPOSED shorter copy: replaces the long help paragraphs of the original page. */
(function () {
'use strict';
/* the firmware's sentences, in plainer words (the page translates these too) */
var FW = {
  'Too cold. Warm the room a little (aim for 16-20 C).': 'It is a little cold. Warm the room up.',
  'Too warm. Cool the room or open a window (aim for 16-20 C).': 'It is warm. Cool the room or open a window.',
  'CO2 is high. Open a window or door for a few minutes.': 'The air is stuffy. Open a window for a few minutes.',
  'CO2 is high. Open a window.': 'The air is stuffy. Open a window.',
  'Too hot. Cool the room.': 'The room is too warm. Cool it down.'
};
var render0 = render;
render = function (s) { if (s) { if (FW[s.tip]) s.tip = FW[s.tip]; if (FW[s.al]) s.al = FW[s.al]; } return render0(s); };
var MAP = [
  ['How well the room held up', 'Room conditions between bedtime and wake time.'],
  ['Sends the readings above', 'Sends readings (no personal info) to Groq or Claude. Runs on your first visit after wake time.'],
  ['A red banner shows', 'A red banner shows when a limit is passed. Beeps stay silent in sleep hours if the switch is on.'],
  ['Needs the sleep schedule on', 'Needs a bedtime and wake-up time. Fades in before wake time.'],
  ['The morning run happens', 'Advice runs on your first visit after wake time.'],
  ['These only change this page', 'These only change this page, not the Sleepy screen.'],
  ['Reset erases all settings', 'Erases all settings, WiFi login and history, then restarts Sleepy.']
];
[].forEach.call(document.querySelectorAll('.m'), function (e) {
  var t = e.textContent.trim();
  for (var i = 0; i < MAP.length; i++) if (t.indexOf(MAP[i][0]) === 0) { e.textContent = MAP[i][1]; break; }
});
})();
