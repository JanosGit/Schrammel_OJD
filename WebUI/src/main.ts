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

import { getSliderState, getToggleState } from '@juce-framework/webview';

import pedalSvg from './assets/pedal.svg?raw';
import { Led } from './controls/Led';
import { showControlHighlights, trackControlParameterIndex } from './controls/ParameterIndex';
import { RotaryKnob } from './controls/RotaryKnob';
import { SlideSwitch } from './controls/SlideSwitch';
import { createJacks } from './Jacks';
import { showMessageOfTheDay } from './MessageOfTheDay';
import { createPedalEdge } from './PedalEdge';
import { setupPresetBar } from './PresetBar';
import { setupResizeCorner } from './ResizeCorner';
import { setupSettingsPage } from './SettingsPage';
import './style.css';

/**
 * The names of the relays in OJDWebEditor.h.
 *
 * Each WebSliderRelay / WebToggleButtonRelay on the C++ side has a SliderState / ToggleState with the same name here.
 */
const relayNames = {
  drive: 'drive',
  tone: 'tone',
  volume: 'volume',
  hpLp: 'hpLp',
  bypass: 'bypass',
} as const;

/** The x distance between the two knob positions of the slide switches in pedal.svg. */
const slideSwitchTravel = 26;

/** Looks up an element of pedal.svg by its id. */
function element<T extends Element = SVGGElement>(id: string): T {
  const e = document.getElementById(id);
  if (e === null) throw new Error(`pedal.svg has no element with id '${id}'`);
  return e as unknown as T;
}

function createControls(): void {
  const popup = document.getElementById('value-popup')!;

  new RotaryKnob(getSliderState(relayNames.drive), element('drive-knob'), popup);
  new RotaryKnob(getSliderState(relayNames.tone), element('tone-knob'), popup);
  new RotaryKnob(getSliderState(relayNames.volume), element('volume-knob'), popup);

  // pedal.svg draws both backgrounds of a switch on top of each other, and the knob in its left position
  new SlideSwitch(
    getToggleState(relayNames.hpLp),
    {
      clickArea: element('hp-lp-switch'),
      background: element('hp-lp-background-lp'),
      alternateBackground: element('hp-lp-background-hp'),
      knob: element('hp-lp-switch-knob'),
      travel: slideSwitchTravel,
    },
    true, // HP
  );

  new SlideSwitch(
    getToggleState(relayNames.bypass),
    {
      clickArea: element('bypass-switch'),
      background: element('bypass-background-bypassed'),
      alternateBackground: element('bypass-background-active'),
      knob: element('bypass-switch-knob'),
      travel: slideSwitchTravel,
    },
    false, // Bypass parameter off: the effect is on
  );

  new Led(getToggleState(relayNames.bypass), element('led-on'), false);

  trackControlParameterIndex();
  showControlHighlights();
}

// Inserting the SVG as markup makes it part of the page (the DOM), so its elements can be changed from code and
// styled by CSS. An <img src="pedal.svg"> would show it as a flat picture instead, like a juce::Drawable.
const container = document.getElementById('pedal')!;
container.innerHTML = pedalSvg;

// Without a fixed size, the SVG scales to fit its container, keeping its aspect ratio (as defined by viewBox)
const svg = container.querySelector('svg')!;
svg.removeAttribute('width');
svg.removeAttribute('height');

createControls();

const pedalBody = document.getElementById('pedal-body')!;
createPedalEdge(pedalBody);
createJacks(pedalBody);

setupPresetBar();
setupSettingsPage();
setupResizeCorner();
void showMessageOfTheDay();

// Browsers only load a font when some visible text needs it. Load it now, so the first value popup already has it.
void document.fonts.load("12px 'Source Code Pro'");

// The initial parameter values arrive from C++ shortly after loading. Switches should jump to them instead of
// sliding, so transitions are only enabled after that.
setTimeout(() => document.body.classList.remove('loading'), 300);
