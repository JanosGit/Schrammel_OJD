/**
 * Checks the ids in the SVG graphics, as an SVG editor can easily change them by accident. Without this check, a missing
 * id would only be noticed when the UI loads, as main.ts looks up the parts of pedal.svg by their id.
 *
 * Runs as part of `npm run build`, or on its own with `npm run check-svg`.
 */
import { readFileSync } from 'node:fs';

const read = (path) => readFileSync(new URL(`../${path}`, import.meta.url), 'utf8');
const findAll = (text, regex) => [...text.matchAll(regex)].map((match) => match[1]);
const findIds = (text) => findAll(text, /\sid="([^"]+)"/g);

const errors = [];

// Each file on its own: no id is used twice, and all references to gradients, filters and clip paths can be resolved
for (const path of ['src/assets/pedal.svg', 'src/assets/backside.svg']) {
  const svg = read(path);
  const ids = findIds(svg);
  const references = [...findAll(svg, /url\(['"]?#([^)'"]+)['"]?\)/g), ...findAll(svg, /href="#([^"]+)"/g)];

  for (const id of new Set(ids.filter((id, i) => ids.indexOf(id) !== i))) errors.push(`${path}: duplicate id '${id}'`);

  for (const id of new Set(references))
    if (!ids.includes(id)) errors.push(`${path}: reference to '${id}', which doesn't exist`);
}

// pedal.svg is inserted into the page, so its ids have to match the code and must not overlap with those of the page
const pedalIds = findIds(read('src/assets/pedal.svg'));
const usedIds = findAll(read('src/main.ts'), /\belement(?:<[^>]*>)?\(\s*['"]([^'"]+)['"]/g);

if (usedIds.length === 0) errors.push("src/main.ts: no element('…') calls found, does this script need an update?");

for (const id of new Set(usedIds))
  if (!pedalIds.includes(id)) errors.push(`src/assets/pedal.svg: no element with id '${id}', which main.ts uses`);

for (const id of findIds(read('index.html')))
  if (pedalIds.includes(id)) errors.push(`src/assets/pedal.svg: id '${id}' is already used in index.html`);

if (errors.length > 0) {
  console.error(errors.join('\n'));
  process.exit(1);
}
