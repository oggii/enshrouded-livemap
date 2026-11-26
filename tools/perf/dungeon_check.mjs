// Players in dungeon interiors: the server sends their last position outside and inDungeon.
//   node tools/perf/dungeon_check.mjs [screenshot.png]
// Passes when a player with inDungeon and a position has a marker with the dungeon icon and
// "in a dungeon" in the list and tooltip, a player with inDungeon and pos null is listed
// without a marker, a normal player is unchanged, and there are no page errors.
import { chromium } from "playwright-core";
import fs from "node:fs";
import http from "node:http";
import os from "node:os";
import path from "node:path";
import { fileURLToPath } from "node:url";

const shot = process.argv[2];
const web = path.join(path.resolve(path.dirname(fileURLToPath(import.meta.url)), "../.."), "web");
const players = [
  { entity: 2, name: "Walker", pos: [3753, 120, 1421], rot: [0, 0, 0, 1], ageMs: 10 },
  { entity: 3, name: "Delver", pos: [3800, 118, 1450], inDungeon: true, ageMs: 10 },
  { entity: 4, name: "Lost", pos: null, inDungeon: true, ageMs: 10 },
];
const state = () => JSON.stringify({ time: { raw: 52e12, dayStart: 216e11, dayEnd: 792e11, isDay: true, ageMs: 10 }, players, weather: null, findsVersion: 0, basesVersion: 0 });
const server = http.createServer((req, res) => {
  const u = new URL(req.url, "http://x");
  if (u.pathname === "/events") {
    res.writeHead(200, { "Content-Type": "text/event-stream" });
    const t = setInterval(() => res.write("data: " + state() + "\n\n"), 250);
    req.on("close", () => clearInterval(t));
    return;
  }
  const stub = { "/state": state(), "/finds": '{"version":0,"ore":[],"chests":[]}', "/bases": '{"version":0,"bases":[]}' }[u.pathname];
  if (stub) { res.writeHead(200, { "Content-Type": "application/json" }); res.end(stub); return; }
  fs.readFile(path.join(web, u.pathname === "/" ? "index.html" : decodeURIComponent(u.pathname)), (e, d) => { if (e) { res.writeHead(404); res.end(); } else { res.writeHead(200); res.end(d); } });
});
await new Promise(r => server.listen(0, "127.0.0.1", r));
const root = path.join(os.homedir(), "AppData", "Local", "ms-playwright");
const chrome = fs.readdirSync(root).filter(d => /^chromium-\d+$/.test(d)).sort().pop();
const browser = await chromium.launch({ executablePath: path.join(root, chrome, "chrome-win64", "chrome.exe") });
const page = await browser.newPage({ viewport: { width: 1600, height: 1000 } });
const errors = [];
page.on("pageerror", e => errors.push(e.message));
await page.goto("http://127.0.0.1:" + server.address().port + "/?key=x");
await page.waitForFunction(() => document.querySelectorAll("#playerList li:not(.empty):not(.placeholder)").length === 3, null, { timeout: 20000 }).catch(() => {});
await page.evaluate(() => window.livemap.map.setView([1430, 3770], 0, { animate: false }));
await page.waitForTimeout(1200);
const seen = await page.evaluate(() => {
  const rows = {};
  for (const li of document.querySelectorAll("#playerList li")) {
    const n = li.querySelector(".name"), c = li.querySelector(".coords");
    if (n) rows[n.textContent] = c ? c.textContent : "";
  }
  const icons = [...document.querySelectorAll(".player-icon")];
  const dungeonIcons = icons.filter(e => e.classList.contains("in-dungeon"));
  const img = dungeonIcons[0] && dungeonIcons[0].querySelector("img.dun");
  return {
    rows,
    markers: icons.length,
    dungeonMarkers: dungeonIcons.length,
    imgShown: !!img && getComputedStyle(img).display !== "none",
    arrowHidden: !!dungeonIcons[0] && getComputedStyle(dungeonIcons[0].querySelector(".arrow")).display === "none"
      && getComputedStyle(dungeonIcons[0].querySelector(".dot")).display === "none",
    labels: [...document.querySelectorAll(".player-label")].map(e => e.textContent),
  };
});
const results = [];
const check = (label, pass, detail) => { results.push(pass); console.log((pass ? "PASS " : "FAIL ") + label + " (" + detail + ")"); };
check("normal player keeps coordinates", /^3753, 1421/.test(seen.rows.Walker || ""), seen.rows.Walker);
check("player in a dungeon reads 'in a dungeon'", seen.rows.Delver === "in a dungeon", seen.rows.Delver);
check("player in a dungeon without position is listed", seen.rows.Lost === "in a dungeon", seen.rows.Lost);
check("two markers (none for pos null)", seen.markers === 2, String(seen.markers));
check("one dungeon marker", seen.dungeonMarkers === 1, String(seen.dungeonMarkers));
check("dungeon icon shown, arrow and dot hidden", seen.imgShown && seen.arrowHidden, `img ${seen.imgShown}, arrow hidden ${seen.arrowHidden}`);
check("tooltip says in a dungeon", seen.labels.includes("Delver · in a dungeon") && seen.labels.includes("Walker"), seen.labels.join(" | "));
if (shot) await page.screenshot({ path: shot });
check("no page errors", !errors.length, errors.join(" | ") || "none");
console.log(results.every(Boolean) ? "ALL PASS" : "SOME FAILED");
await browser.close();
server.close();
