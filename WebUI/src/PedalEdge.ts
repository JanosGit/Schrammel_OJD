/*

This file is part of the Schrammel OJD audio plugin.
Copyright (C) 2026  Janos Buttgereit

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, write to the Free Software Foundation,
Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301  USA

 */

/** The housing's outline in pedal.svg and backside.svg, relative to the centre of the graphic, in SVG units. */
const halfWidth = 365 / 2;
const halfHeight = 731.461 / 2;
const cornerRadius = 40;

/** More strips make the corners rounder. */
const stripsPerCorner = 8;

/**
 * Adds the edge of the housing, which is only visible while the pedal flips.
 *
 * CSS can only draw flat rectangles in 3D, so the edge consists of narrow strips standing upright along the outline,
 * like the staves of a barrel. Front and back are drawn by the two SVGs.
 *
 * This only sets the position of each strip along the outline. Its depth and colour, and the 3D transform, are defined
 * by .pedal-edge in style.css.
 */
export function createPedalEdge(body: HTMLElement): void {
  // The straight left and right sides. There's none for top and bottom: they can't be seen in a flip to the side.
  const straightLength = 2 * (halfHeight - cornerRadius);
  addStrip(body, halfWidth, 0, 0, straightLength);
  addStrip(body, -halfWidth, 0, 180, straightLength);

  const degreesPerStrip = 90 / stripsPerCorner;
  const stripLength = 2 * cornerRadius * Math.tan(((degreesPerStrip / 2) * Math.PI) / 180);

  for (let i = 0; i < 4 * stripsPerCorner; ++i) {
    // The direction the strip faces: 0° is right, 90° is down
    const degrees = (i + 0.5) * degreesPerStrip;
    const radians = (degrees * Math.PI) / 180;
    const x = Math.cos(radians);
    const y = Math.sin(radians);

    addStrip(
      body,
      Math.sign(x) * (halfWidth - cornerRadius) + x * cornerRadius,
      Math.sign(y) * (halfHeight - cornerRadius) + y * cornerRadius,
      degrees,
      stripLength,
    );
  }
}

function addStrip(body: HTMLElement, x: number, y: number, degrees: number, length: number): void {
  const strip = document.createElement('div');
  strip.className = 'pedal-edge';
  strip.style.setProperty('--x', String(x));
  strip.style.setProperty('--y', String(y));
  strip.style.setProperty('--angle', `${degrees}deg`);
  strip.style.setProperty('--length', String(length + 1)); // A little overlap avoids gaps between the strips
  body.append(strip);
}
