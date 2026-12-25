import { mkdirSync, writeFileSync, existsSync, rmSync } from 'node:fs';
import { spawnSync } from 'node:child_process';
import { join, dirname } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

export const root = join(dirname(fileURLToPath(import.meta.url)), '..');
const obj = join(root, 'obj');
mkdirSync(obj, { recursive: true });

const env = process.env;
const browser = [env['ProgramFiles(x86)'] + '/Microsoft/Edge/Application/msedge.exe', env.ProgramFiles + '/Microsoft/Edge/Application/msedge.exe',
  env.ProgramFiles + '/Google/Chrome/Application/chrome.exe'].find(p => existsSync(p));
if (!browser) { console.log('No Edge or Chrome found.'); process.exit(1); }

// Renders one HTML string to a PNG. Transparent unless the page paints a background.
export function shot(html, w, h, out) {
  const page = join(obj, 'page.html');
  writeFileSync(page, '<!doctype html><meta charset="utf-8">' + html);
  if (existsSync(out)) rmSync(out);
  mkdirSync(dirname(out), { recursive: true });
  spawnSync(browser, ['--headless=new', '--disable-gpu', '--hide-scrollbars', '--no-first-run', '--allow-file-access-from-files',
    '--user-data-dir=' + join(obj, 'browser'), '--default-background-color=00000000', '--force-device-scale-factor=1',
    `--window-size=${w},${h}`, '--virtual-time-budget=2500', '--screenshot=' + out, pathToFileURL(page).href], { stdio: 'ignore', timeout: 60000 });
  if (!existsSync(out)) { console.log('FAILED ' + out); process.exit(1); }
  console.log('wrote ' + out.slice(root.length + 1));
}

// plate.mjs is the picked logo. The rounds are the sheets that led to it.
for (const m of ['round2', 'round3', 'round4', 'round5', 'plate', 'muted', 'sharp', 'bevel', 'eighties', 'goose', 'period', 'tworail','products'])
  if (existsSync(join(root, 'tools', m + '.mjs'))) await (await import(`./${m}.mjs`)).default(shot, root);
