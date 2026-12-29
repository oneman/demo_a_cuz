// Read console commands on stdin, print what the web page's console prints.
const { Rig } = require('../web/core.js');
const rig = new Rig(require('../web/rig.js'));
const flush = () => { for (const s of rig.lines) console.log(s); rig.lines.length = 0; };
rig.lines.length = 0;
for (const line of require('fs').readFileSync(0, 'utf8').split('\n')) if (line.trim()) { rig.exec(line); flush(); }
