// Phone side: the app's settings page in the Pebble phone app doubles as a
// remote control. Tapping a button closes the page and tells the watch to
// stop (or restart) the alarm.

var COMMAND_STOP = 0;
var COMMAND_RING = 1;

var PAGE =
  '<!DOCTYPE html><html><head>' +
  '<meta name="viewport" content="width=device-width,initial-scale=1">' +
  '<title>Find My Watch</title>' +
  '<style>' +
  'body{font-family:-apple-system,Roboto,sans-serif;margin:0;padding:24px;' +
  'background:#1b1b1b;color:#fff;text-align:center}' +
  'h1{font-size:22px;margin:8px 0 12px}p{color:#bbb;margin:0 0 12px;line-height:1.4}' +
  '.last{margin-bottom:24px}' +
  'a{display:block;padding:20px;margin:14px 0;border-radius:14px;' +
  'font-size:20px;font-weight:600;text-decoration:none;color:#fff}' +
  '.stop{background:#d32f2f}.ring{background:#444}' +
  '</style></head><body>' +
  '<h1>Find My Watch</h1>' +
  '<p>Opening this page starts Find My Watch on your watch. ' +
  'It rings and vibrates until it\'s found.</p>' +
  '<p class="last">Found it? Tap <b>Stop alarm</b> here or press any button on the watch. ' +
  'It also stops by itself after 5 minutes. ' +
  'Your watch needs to be connected to your phone over Bluetooth.</p>' +
  '<a class="stop" href="pebblejs://close#stop">Stop alarm</a>' +
  '<a class="ring" href="pebblejs://close#ring">Ring again</a>' +
  '<a class="ring" href="pebblejs://close#">Cancel</a>' +
  '</body></html>';

function sendCommand(command) {
  Pebble.sendAppMessage({ Command: command },
    function () { console.log('Sent command ' + command); },
    function (e) { console.log('Failed to send command ' + command + ': ' + JSON.stringify(e)); });
}

Pebble.addEventListener('ready', function () {
  console.log('Find My Watch phone side ready');
});

Pebble.addEventListener('showConfiguration', function () {
  Pebble.openURL('data:text/html,' + encodeURIComponent(PAGE));
});

Pebble.addEventListener('webviewclosed', function (e) {
  var choice = e && e.response ? decodeURIComponent(e.response) : '';
  if (choice === 'stop') {
    sendCommand(COMMAND_STOP);
  } else if (choice === 'ring') {
    sendCommand(COMMAND_RING);
  }
});
