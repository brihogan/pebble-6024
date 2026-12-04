var Clay = require('@rebble/clay');
var clayConfig = require('./config');
var customClay = require('./custom-clay');
var clay = new Clay(clayConfig, customClay);
var messageKeys = require('message_keys');

// Resolve coordinates for weather and the sun arc. With "Use phone location"
// on (the default), ask the phone first — under pypkjs (the emulator) the
// geolocation API is itself an IP lookup, so it works there too — then fall
// back to a direct IP geolocation service, then the last cached fix, and
// finally the manual settings values. cb(lat, lon, isAuto).
function resolveLocation(settings, cb) {
  var manualLat = parseFloat(settings.Latitude) || 28.5384;
  var manualLon = parseFloat(settings.Longitude) || -81.3789;
  if (settings.UsePhoneLocation === false) {
    cb(manualLat, manualLon, false);
    return;
  }

  var cached = null;
  try {
    cached = JSON.parse(localStorage.getItem('last-fix'));
  } catch (e) {}

  function done(lat, lon) {
    try {
      localStorage.setItem('last-fix', JSON.stringify({ lat: lat, lon: lon }));
    } catch (e) {}
    cb(lat, lon, true);
  }
  function fail() {
    if (cached && typeof cached.lat === 'number') {
      cb(cached.lat, cached.lon, true);
    } else {
      cb(manualLat, manualLon, false);
    }
  }
  function ipLookup() {
    var xhr = new XMLHttpRequest();
    xhr.onload = function () {
      try {
        var d = JSON.parse(xhr.responseText);
        if (typeof d.latitude === 'number' && typeof d.longitude === 'number') {
          done(d.latitude, d.longitude);
          return;
        }
      } catch (e) {}
      fail();
    };
    xhr.onerror = function () { fail(); };
    xhr.open('GET', 'https://ipapi.co/json/');
    xhr.send();
  }
  if (navigator.geolocation && navigator.geolocation.getCurrentPosition) {
    navigator.geolocation.getCurrentPosition(function (pos) {
      done(pos.coords.latitude, pos.coords.longitude);
    }, ipLookup, { timeout: 10000, maximumAge: 30 * 60 * 1000 });
  } else {
    ipLookup();
  }
}

// Weather via Open-Meteo (no API key). Coordinates come from the phone or
// the saved settings (see resolveLocation); Clay mirrors settings into
// localStorage.
function fetchWeather() {
  var settings = {};
  try {
    settings = JSON.parse(localStorage.getItem('clay-settings')) || {};
  } catch (e) {}
  resolveLocation(settings, function (lat, lon, isAuto) {
    fetchWeatherAt(settings, lat, lon, isAuto);
  });
}

function fetchWeatherAt(settings, lat, lon, isAuto) {
  var unit = settings.TempUnit === false ? 'celsius' : 'fahrenheit';
  var url = 'https://api.open-meteo.com/v1/forecast' +
    '?latitude=' + lat + '&longitude=' + lon +
    '&current=temperature_2m,weather_code' +
    '&daily=temperature_2m_max,temperature_2m_min' +
    '&hourly=precipitation_probability' +
    '&forecast_days=2&timezone=auto&temperature_unit=' + unit;

  var xhr = new XMLHttpRequest();
  xhr.onload = function () {
    try {
      var d = JSON.parse(xhr.responseText);
      // WMO weather code -> 0 sunny, 1 cloudy/fog, 2 precipitation
      var code = d.current.weather_code;
      var cond = code >= 51 ? 2 : (code >= 2 ? 1 : 0);
      // Rain probability for the next 24 hours, indexed by hour-of-day so
      // each value lands at its position on the watch's 24-hour dial
      var rain = [];
      for (var k = 0; k < 24; k++) { rain.push(0); }
      var times = d.hourly.time;
      var probs = d.hourly.precipitation_probability;
      var start = 0;
      var nowH = new Date();
      for (var i = 0; i < times.length; i++) {
        var ti = new Date(times[i]);
        if (ti >= nowH) { start = Math.max(0, i - 1); break; }
      }
      for (var j = start; j < Math.min(start + 24, times.length); j++) {
        var hod = parseInt(times[j].substr(11, 2), 10);
        rain[hod] = Math.max(0, Math.min(100, Math.round(probs[j] || 0)));
      }
      var payload = {
        TempCurrent: Math.round(d.current.temperature_2m),
        TempHigh: Math.round(d.daily.temperature_2m_max[0]),
        TempLow: Math.round(d.daily.temperature_2m_min[0]),
        TempCondition: cond
      };
      // Array keys must be addressed by numeric id (the 'RainProb[24]'
      // declaration makes the bare name unresolvable)
      payload[messageKeys.RainProb] = rain;
      // Auto-resolved fixes also steer the watch's sun arc (the C side
      // parses these as coordinate strings)
      if (isAuto) {
        payload.Latitude = lat.toFixed(4);
        payload.Longitude = lon.toFixed(4);
      }
      Pebble.sendAppMessage(payload, function () {
        console.log('weather sent');
      }, function (e) {
        console.log('weather send failed: ' + JSON.stringify(e));
      });
    } catch (e) {
      console.log('weather parse failed: ' + e);
    }
  };
  xhr.onerror = function () {
    console.log('weather fetch failed');
  };
  xhr.open('GET', url);
  xhr.send();
}

Pebble.addEventListener('ready', function () {
  fetchWeather();
  setInterval(fetchWeather, 30 * 60 * 1000);
});

// Settings saves may change location or units — refetch shortly after
Pebble.addEventListener('webviewclosed', function () {
  setTimeout(fetchWeather, 2000);
});
