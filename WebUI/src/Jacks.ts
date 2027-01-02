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

/**
 * The position of the jacks relative to the centre of the pedal, in SVG units.
 *
 * They sit in the middle of the sides, so they are farther away from the viewer than the front of the pedal, and
 * perspective draws them a bit smaller and closer to the centre. y and the profile below are about 3.5 % larger than
 * they should appear, to make up for that.
 */
const distanceFromCentre = 365 / 2;
const y = 152;

/** The number of flat strips that approximate the round shape. */
const numStrips = 16;

/**
 * The outline of a jack: its radius at some distances from the housing, like the profile of a turned part.
 *
 * The barrel has to have room for a hole that looks right for a 6.3 mm plug (about 17 units, if the housing is 65 mm
 * wide).
 */
const profile = [
  { distance: 0, radius: 36.2 },
  { distance: 13.8, radius: 36.2 },
  { distance: 18.2, radius: 24.5 },
  { distance: 27, radius: 24 },
];

/**
 * Adds the input and output jack to the sides of the pedal.
 *
 * As they have to be visible from the front, the back and the side, they are round 3D bodies made of flat strips, like
 * the edge in PedalEdge.ts.
 *
 * Each jack is an element of its own that contains the strips. They are positioned as if the jack pointed to the right,
 * the left one is simply turned around by the .left rule in style.css.
 */
export function createJacks(body: HTMLElement): void {
  for (const side of ['left', 'right']) {
    const jack = document.createElement('div');
    jack.className = `jack ${side}`;
    jack.style.setProperty('--x', String(side === 'left' ? -distanceFromCentre : distanceFromCentre));
    jack.style.setProperty('--y', String(y));

    for (let i = 1; i < profile.length; ++i) addRing(jack, profile[i - 1], profile[i]);

    // A dark disc below the cone, so that the housing doesn't shine through the tiny gaps between the cone's strips
    addDisc(jack, 'jack-disc', profile[1]);
    addDisc(jack, 'jack-disc jack-socket', profile[profile.length - 1]);

    body.append(jack);
  }
}

type ProfilePoint = (typeof profile)[number];

function addDisc(jack: HTMLElement, className: string, { distance, radius }: ProfilePoint): void {
  const disc = document.createElement('div');
  disc.className = className;
  setNumbers(disc, { '--distance': distance, '--radius': radius });
  jack.append(disc);
}

/** Adds the strips between two points of the profile: a cylinder if both have the same radius, otherwise a cone. */
function addRing(jack: HTMLElement, from: ProfilePoint, to: ProfilePoint): void {
  const length = to.distance - from.distance;
  const slope = from.radius - to.radius;
  const stripHeight = 2 * from.radius * Math.tan(Math.PI / numStrips);

  for (let i = 0; i < numStrips; ++i) {
    const degrees = (i * 360) / numStrips;

    const strip = document.createElement('div');
    strip.className = 'jack-strip';
    setNumbers(strip, {
      '--distance': (from.distance + to.distance) / 2,
      '--radius': (from.radius + to.radius) / 2,
      '--width': Math.hypot(length, slope) + 1.5, // A little overlap avoids gaps between the strips
      '--height': stripHeight + 0.5,
      '--taper': to.radius / from.radius,
    });
    strip.style.setProperty('--angle', `${degrees}deg`);
    strip.style.setProperty('--tilt', `${Math.atan2(slope, length)}rad`);

    // The light comes from above: 90° is the strip facing up, 270° the one facing down
    const lightness = 23 + 9 * Math.sin((degrees * Math.PI) / 180);
    strip.style.backgroundColor = `hsl(60, 5%, ${lightness}%)`;

    jack.append(strip);
  }
}

function setNumbers(element: HTMLElement, properties: Record<string, number>): void {
  for (const [name, value] of Object.entries(properties)) element.style.setProperty(name, String(value));
}
