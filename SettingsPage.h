#pragma once
#include <Arduino.h>

const char SETTINGS_PAGE[] PROGMEM = R"PAGE(
<!doctype html>
<html lang="en">
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Flight Tracker</title>
<link rel="stylesheet" href="https://unpkg.com/leaflet@1.9.4/dist/leaflet.css"
 integrity="sha256-p4NxAoJBhIIN+hmNHrzRCf9tD/miZyoHS5obTRR9BMY=" crossorigin="anonymous">
<style>
*{box-sizing:border-box}
body{margin:0;background:#0b1521;color:#ebf4ff;font:16px/1.45 system-ui,sans-serif}
main{width:min(100%,660px);margin:auto;padding:24px 16px}
h1{font-size:26px;margin:6px 0 20px}
small,a,output,#status{color:#61e5c4}
section{padding:18px;border-radius:16px;background:#152536}
label{display:block;color:#cad9e8;font-size:14px}
input,button,select{font:inherit;font-size:16px;padding:12px;border:1px solid #38506b;border-radius:8px;
background:#0b1521;color:inherit;width:100%;margin:6px 0 12px;min-width:0;accent-color:#61e5c4}
button{color:#092720;background:#61e5c4;font-weight:650;cursor:pointer;border:none}
output{float:right;font-weight:600}
input[type=range]{padding:6px 0}
#search,.coords{display:grid;grid-template-columns:1fr auto;gap:10px}
.coords{grid-template-columns:1fr 1fr}
#map{height:clamp(250px,40vh,365px);border-radius:10px;background:#253747;margin:14px 0}
#credit{font-size:12px;color:#b1c6da}
#results{font-size:14px}
#status{margin-top:12px}
#map .leaflet-control-attribution{font-size:10px}
</style>
<main>
<small>ESP32 &nbsp; / &nbsp; LOCAL SETTINGS</small>
<h1>Flight Tracker</h1>
<section>
<form id="login">
<label>Code shown on your display
<input id="code" required maxlength="12" autocomplete="off" autocapitalize="characters" spellcheck="false"></label>
<button>Open settings</button>
</form>
<div id="editor" hidden>
<form id="search"><input id="city" placeholder="City or town" aria-label="City" minlength="2" required>
<button>Search</button></form>
<select id="results" aria-label="Search results" hidden></select>
<div id="credit">City search by <a href="https://open-meteo.com/" target="_blank" rel="noopener">Open-Meteo</a> / GeoNames</div>
<div id="map">Map unavailable. Enter coordinates below.</div>
<form id="settings">
<div class="coords">
<label>Latitude<input required type="number" step="any" min="-85" max="85" name="lat" id="lat"></label>
<label>Longitude<input required type="number" step="any" min="-180" max="180" name="lon" id="lon"></label>
</div>
<label>Search radius <output id="km"></output>
<input type="range" min="10" max="100" name="radius" id="radius"></label>
<label>Display brightness <output id="percent"></output>
<input type="range" min="10" max="100" name="brightness" id="brightness"></label>
<button>Save changes</button>
</form>
<details><summary>Change Wi-Fi network</summary><p>While connected, hold BOOT for 4 seconds. Join the setup network shown on the display. Your previous credentials remain saved until the new connection succeeds.</p></details>
</div>
<div id="status" role="status"></div>
</section>
</main>
<script defer src="https://unpkg.com/leaflet@1.9.4/dist/leaflet.js"
 integrity="sha256-20nQCchB9co0qIjJZRGuk2/Z9VM+kNiyxNV1lvTlZBo=" crossorigin="anonymous"></script>
<script>
const el = id => document.getElementById(id);
const statusText = text => el('status').textContent = text;
let map, marker, circle, code;
async function request(body) {
    const response = await fetch('/settings', {
        headers: {'X-Device-Code': code},
        method: body ? 'POST' : 'GET', body
    });
    const text = await response.text();
    if (!response.ok) throw Error(text);
    return text;
}
function draw(fit) {
    const meters = Number(el('radius').value) * 1000;
    el('km').value = meters / 1000 + ' km';
    el('percent').value = el('brightness').value + '%';
    if (!map || !el('lat').checkValidity() || !el('lon').checkValidity()) return;
    const point = [el('lat').valueAsNumber, el('lon').valueAsNumber];
    if (!marker) {
        marker = L.circleMarker(point,{radius:6,color:'#fff',fillColor:'#123dcc',fillOpacity:1}).addTo(map);
        circle = L.circle(point,{radius:meters,color:'#0962bc',weight:2,fillOpacity:0.11,interactive:false}).addTo(map);
    }
    marker.setLatLng(point);
    circle.setLatLng(point).setRadius(meters);
    if (fit) map.fitBounds(circle.getBounds(),{padding:[10,10],animate:false});
}
function choose(lat,lon,fit) {
    el('lat').value = Number(lat).toFixed(6);
    el('lon').value = Number(lon).toFixed(6);
    draw(fit);
    statusText('Unsaved changes');
}
function initMap() {
    if (!window.L || map || el('editor').hidden) return;
    el('map').textContent = '';
    map = L.map('map',{worldCopyJump:true}).setView([52,19],5);
    L.tileLayer('https://tile.openstreetmap.org/{z}/{x}/{y}.png',{
        maxZoom:19, attribution:'&copy; <a href="https://www.openstreetmap.org/copyright">OpenStreetMap contributors</a>'
    }).addTo(map);
    map.on('click', event => {
        const p = event.latlng.wrap();
        if (Math.abs(p.lat)<=85) choose(p.lat,p.lng,false);
    });
    draw(true);
}
window.addEventListener('load',initMap);
el('login').onsubmit = async event => {
    event.preventDefault();
    code = el('code').value.trim().toUpperCase();
    try {
        const data = JSON.parse(await request());
        for (const key of ['radius','brightness']) el(key).value = data[key];
        if (data.configured) choose(data.lat,data.lon,false);
        el('login').hidden = true;
        el('editor').hidden = false;
        draw(false);
        initMap();
        statusText(data.configured ? '' : 'Select a location or enter coordinates.');
    } catch(error) { statusText(error.message); }
};
el('search').onsubmit = async event => {
    event.preventDefault();
    const results = el('results');
    results.hidden = true;
    statusText('Searching...');
    try {
        const url = 'https://geocoding-api.open-meteo.com/v1/search?count=6&name=' + encodeURIComponent(el('city').value.trim());
        const response = await fetch(url);
        if (!response.ok) throw Error();
        const places = (await response.json()).results || [];
        results.replaceChildren(new Option('Choose a location',''));
        places.forEach((p,i)=>results.add(new Option([p.name,p.admin1,p.country].filter(Boolean).join(', '),i)));
        results.hidden = !places.length;
        results.onchange = () => {
            const place = places[results.value];
            if (place) choose(place.latitude,place.longitude,true);
        };
        statusText(places.length ? '' : 'No results. Try a nearby town.');
    } catch { statusText('Search unavailable. Enter coordinates instead.'); }
};
el('settings').oninput = () => { draw(false); statusText('Unsaved changes'); };
for (const id of ['lat','lon','radius']) el(id).onchange = () => draw(true);
el('settings').onsubmit = async event => {
    event.preventDefault();
    try { statusText(await request(new URLSearchParams(new FormData(event.target)))); }
    catch (error) { statusText(error.message); }
};
</script>
</html>
)PAGE";
