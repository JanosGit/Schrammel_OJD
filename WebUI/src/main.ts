import { getSliderState, getToggleState } from '@juce-framework/webview';

import pedalSvg from './assets/pedal.svg?raw';
import { Led } from './controls/Led';
import { showControlHighlights, trackControlParameterIndex } from './controls/ParameterIndex';
import { RotaryKnob } from './controls/RotaryKnob';
import { SlideSwitch } from './controls/SlideSwitch';
import { createJacks } from './Jacks';
import { showMessageOfTheDay } from './MessageOfTheDay';
import { createPedalEdge } from './PedalEdge';
import { setupResizeCorner } from './ResizeCorner';
import { setupSettingsPage } from './SettingsPage';
import './style.css';

/**
 * The names of the relays in OJDWebEditor.h. Each WebSliderRelay / WebToggleButtonRelay on the C++ side has a
 * SliderState / ToggleState with the same name here.
 */
const relayNames = {
  drive: 'drive',
  tone: 'tone',
  volume: 'volume',
  hpLp: 'hpLp',
  bypass: 'bypass',
} as const;

/** The x distance between the two knob positions of the slide switches in pedal.svg */
const slideSwitchTravel = 26;

/** Looks up an element of pedal.svg by its id */
function element<T extends Element = SVGGElement>(id: string): T {
  const e = document.getElementById(id);
  if (e === null) throw new Error(`pedal.svg has no element with id '${id}'`);
  return e as unknown as T;
}

function createControls(): void {
  const popup = document.getElementById('value-popup')!;

  new RotaryKnob(getSliderState(relayNames.drive), element('Poti_Drive'), popup);
  new RotaryKnob(getSliderState(relayNames.tone), element('Poti_Tone'), popup);
  new RotaryKnob(getSliderState(relayNames.volume), element('Poti_Volume'), popup);

  // pedal.svg draws both backgrounds of a switch on top of each other, and the knob in its left position
  new SlideSwitch(
    getToggleState(relayNames.hpLp),
    {
      clickArea: element('LP'),
      background: element('Schalter_LP'),
      alternateBackground: element('Schalter_HP'),
      knob: element('Knopf_LP'),
      travel: slideSwitchTravel,
    },
    true, // HP
  );

  new SlideSwitch(
    getToggleState(relayNames.bypass),
    {
      clickArea: element('Bypass_Off'),
      background: element('Bypass_BG'),
      alternateBackground: element('Bypass_On__Bypass_BG'),
      knob: element('Knopf_Bypass'),
      travel: slideSwitchTravel,
    },
    false, // Bypass parameter off: the effect is on
  );

  new Led(getToggleState(relayNames.bypass), element('LED_RedState'), false);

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

setupSettingsPage();
setupResizeCorner();
void showMessageOfTheDay();

// Browsers only load a font when some visible text needs it. Load it now, so the first value popup already has it.
void document.fonts.load("12px 'Source Code Pro'");

// The initial parameter values arrive from C++ shortly after loading. Switches should jump to them instead of
// sliding, so transitions are only enabled after that.
setTimeout(() => document.body.classList.remove('loading'), 300);
