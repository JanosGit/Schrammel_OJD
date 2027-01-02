/*

This file is part of the Schrammel OJD audio plugin.
Copyright (C) 2027  Janos Buttgereit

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

import type { ControlHighlight } from '../../src/controls/ParameterIndex';
import type { PresetBarState } from '../../src/PresetBar';
import type { PluginInfo } from '../../src/SettingsPage';
import { messages, presetLists, saveResults, type Scenario } from './scenarios';

type ParameterValue = number | boolean;
type Values = Record<string, ParameterValue>;

/**
 * The parameters, in the order of OJDParameters::createParameterLayout, which defines the parameter index.
 *
 * The keys are the names of the relays in OJDWebEditor.h. Numbers are sliders, booleans are toggle buttons.
 */
const parameters: Record<string, { name: string; defaultValue: ParameterValue }> = {
  drive: { name: 'Drive', defaultValue: 1.65 },
  tone: { name: 'Tone', defaultValue: 5 },
  volume: { name: 'Volume', defaultValue: 8.35 },
  hpLp: { name: 'HP / LP', defaultValue: false },
  bypass: { name: 'Bypass', defaultValue: false },
};

/** The range of all sliders, see OJDParameters::Sliders::displayRange. */
const sliderRange = { start: 0, end: 10, skew: 1, interval: 0.01 };
const sliderPrefix = '__juce__slider';
const togglePrefix = '__juce__toggle';

/** The characters StateAndPresetManager doesn't allow in the names of new presets. */
const forbiddenCharacters = [...'/\\:*?"<>|'];

/** How long the mock takes to answer the request for the message of the day, like the timer in OJDWebEditor. */
const messageDelayMs = 100;

const pluginInfo: PluginInfo = {
  version: '0.9.9',
  commit: '0123456789abcdef0123456789abcdef01234567',
  branch: 'mock',
  buildDate: '1 Jan 2027 12:00:00',
};

interface NativeFunctionCall {
  name: string;
  params: unknown[];
  resultId: number;
}

/** What the playground gets told when the user drags the resize corner, see ResizeCorner.ts. */
export type ResizeListener = (type: 'started' | 'dragged', heightFactor: number) => void;

/**
 * Replaces the C++ side of the plugin while the page runs in a normal browser.
 *
 * It exchanges the same messages with the page as OJDWebEditor and the JUCE relays, so the page doesn't need to know
 * about it. It only imitates what is visible in the UI, there's no audio.
 */
export class MockBackend {
  /** Set by the playground, which owns the frame that stands for the plugin window. */
  onResize: ResizeListener | undefined;

  private values: Values = Object.fromEntries(
    Object.entries(parameters).map(([id, { defaultValue }]) => [id, defaultValue]),
  );
  private readonly presets: Map<string, Values>;
  private currentPreset = '';
  private isModified = false;

  private undoStack: Values[] = [];
  private redoStack: Values[] = [];

  /** The values when a slider drag has started, until the first change makes it an undo step. */
  private valuesAtDragStart: Values | undefined;
  private automationTimer: number | undefined;

  constructor(private readonly scenario: Scenario) {
    // Each preset gets other values, so that loading one is visible
    this.presets = new Map(
      presetLists[scenario.presets].value.map((name, i) => [
        name,
        { drive: (i * 3.7 + 2) % 10, tone: (i * 2.3 + 4) % 10, volume: (i * 1.3 + 6) % 10, hpLp: i % 2 === 1 },
      ]),
    );

    const [firstPreset] = this.presets.keys();
    if (firstPreset !== undefined) this.applyPreset(firstPreset);
  }

  /** The object that JUCE creates in the web view of the plugin. Its JavaScript library adds the rest. */
  createJuceGlobal(): Window['__JUCE__'] {
    const ids = Object.keys(parameters);

    return {
      postMessage: (message: string) => this.handleMessage(message),
      initialisationData: {
        __juce__platform: [],
        __juce__functions: ['getMessageOfTheDay', 'savePreset'],
        __juce__registeredGlobalEventIds: [],
        __juce__sliders: ids.filter((id) => typeof this.values[id] === 'number'),
        __juce__toggles: ids.filter((id) => typeof this.values[id] === 'boolean'),
        __juce__comboBoxes: [],
        pluginInfo: [pluginInfo],
      },
    } as unknown as Window['__JUCE__'];
  }

  /** Moves all controls continuously, like automation that is played back by the host. */
  setAutomationEnabled(isEnabled: boolean): void {
    window.clearInterval(this.automationTimer);
    if (!isEnabled) return;

    const start = performance.now();

    this.automationTimer = window.setInterval(() => {
      const seconds = (performance.now() - start) / 1000;

      Object.entries(this.values).forEach(([id, value], i) => {
        // Different speeds, so that the controls don't move in parallel
        const phase = seconds * (1 + 0.3 * i);
        this.setValue(id, typeof value === 'number' ? 5 - 5 * Math.cos(phase) : Math.sin(phase) < 0);
      });
    }, 30);
  }

  /** Highlights the control of a single parameter like Pro Tools does, or none for an index of -1. */
  setHighlightedParameter(parameterIndex: number): void {
    Object.keys(parameters).forEach((_, i) => {
      const highlight: ControlHighlight = {
        parameterIndex: i,
        isHighlighted: i === parameterIndex,
        colour: '#ff0000',
      };
      this.send('controlHighlight', highlight);
    });
  }

  /** Sends an event to the page. It arrives a bit later, as in the plugin. */
  private send(eventId: string, payload: unknown, delayMs = 0): void {
    setTimeout(() => window.__JUCE__.backend.emitByBackend(eventId, JSON.stringify(payload)), delayMs);
  }

  /** Receives everything the page sends. */
  private handleMessage(message: string): void {
    const { eventId, payload } = JSON.parse(message);

    if (eventId.startsWith(sliderPrefix)) return this.handleControlEvent(eventId.slice(sliderPrefix.length), payload);
    if (eventId.startsWith(togglePrefix)) return this.handleControlEvent(eventId.slice(togglePrefix.length), payload);

    switch (eventId) {
      case '__juce__invoke':
        return this.callNativeFunction(payload);
      case 'presetBarReady':
        return this.sendPresetBarState();
      case 'loadPreset':
        return this.loadPreset(payload.name);
      case 'undo':
        return this.restoreValues(this.undoStack, this.redoStack);
      case 'redo':
        return this.restoreValues(this.redoStack, this.undoStack);
      case 'resizeStarted':
        return this.onResize?.('started', 1);
      case 'resizeDragged':
        return this.onResize?.('dragged', payload.height);
      case '__juce__controlParameterIndexChanged':
        return; // Only matters to the host
      default:
        console.warn(`The mock of the plugin doesn't know the event '${eventId}'`, payload);
    }
  }

  private handleControlEvent(id: string, event: { eventType: string; value: ParameterValue }): void {
    if (!(id in parameters)) {
      console.warn(`The mock of the plugin has no parameter '${id}', add it to MockBackend.ts`);
      return;
    }

    switch (event.eventType) {
      case 'requestInitialUpdate':
        this.sendProperties(id);
        this.sendValue(id);
        break;
      case 'sliderDragStarted':
        this.valuesAtDragStart = { ...this.values };
        break;
      case 'sliderDragEnded':
        this.valuesAtDragStart = undefined;
        break;
      case 'valueChanged':
        if (event.value === this.values[id]) break;

        // A whole drag is a single undo step, and each click on a switch is one
        if (typeof event.value === 'boolean') this.addUndoStep({ ...this.values });
        else if (this.valuesAtDragStart !== undefined) this.addUndoStep(this.valuesAtDragStart);

        this.valuesAtDragStart = undefined;
        this.setValue(id, event.value);
        break;
    }
  }

  private sendProperties(id: string): void {
    const common = {
      eventType: 'propertiesChanged',
      name: parameters[id].name,
      parameterIndex: Object.keys(parameters).indexOf(id),
    };

    if (typeof this.values[id] === 'number') {
      const numSteps = (sliderRange.end - sliderRange.start) / sliderRange.interval + 1;
      this.send(sliderPrefix + id, { ...common, ...sliderRange, label: '', numSteps });
    } else {
      this.send(togglePrefix + id, common);
    }
  }

  private sendValue(id: string): void {
    const value = this.values[id];
    this.send((typeof value === 'number' ? sliderPrefix : togglePrefix) + id, { eventType: 'valueChanged', value });
  }

  private setValue(id: string, value: ParameterValue): void {
    if (this.values[id] === value) return;

    this.values[id] = value;
    this.sendValue(id);

    // The bypass isn't part of a preset
    if (id !== 'bypass' && this.currentPreset !== '' && !this.isModified) {
      this.isModified = true;
      this.sendPresetBarState();
    }
  }

  private setValues(values: Values): void {
    for (const [id, value] of Object.entries(values)) this.setValue(id, value);
  }

  private addUndoStep(values: Values): void {
    this.undoStack.push(values);
    this.redoStack = [];
    this.sendPresetBarState();
  }

  /** Goes back to the last values of one stack, and puts the current ones onto the other stack. */
  private restoreValues(from: Values[], to: Values[]): void {
    const values = from.pop();
    if (values === undefined) return;

    to.push({ ...this.values });
    this.setValues(values);
    this.sendPresetBarState();
  }

  /** Makes a preset the current one without telling the page. Like in the plugin, this clears the undo history. */
  private applyPreset(name: string): void {
    this.values = { ...this.values, ...this.presets.get(name) };
    this.currentPreset = name;
    this.isModified = false;
    this.undoStack = [];
    this.redoStack = [];
  }

  private loadPreset(name: string): void {
    if (!this.presets.has(name)) return;

    this.applyPreset(name);
    for (const id of Object.keys(parameters)) this.sendValue(id);
    this.sendPresetBarState();
  }

  /** Returns an error message, or an empty string if the preset was saved. */
  private savePreset(name: string): string {
    const error = saveResults[this.scenario.save].value;
    if (error !== '') return error;

    const charactersFound = forbiddenCharacters.filter((character) => name.includes(character));
    if (charactersFound.length > 0) return `A preset name can't contain ${charactersFound.join(' ')}`;

    const { bypass: _, ...presetValues } = this.values;
    this.presets.set(name, presetValues);
    this.loadPreset(name);
    return '';
  }

  private callNativeFunction({ name, params, resultId }: NativeFunctionCall): void {
    const complete = (result: unknown, delayMs = 0) =>
      this.send('__juce__complete', { promiseId: resultId, result }, delayMs);

    if (name === 'getMessageOfTheDay') complete(messages[this.scenario.message].value, messageDelayMs);
    else if (name === 'savePreset') complete(this.savePreset(String(params[0])));
    else console.warn(`The mock of the plugin has no native function '${name}', add it to MockBackend.ts`);
  }

  private sendPresetBarState(): void {
    const state: PresetBarState = {
      presets: [...this.presets.keys()],
      currentPreset: this.currentPreset,
      isModified: this.isModified,
      canUndo: this.undoStack.length > 0,
      canRedo: this.redoStack.length > 0,
    };
    this.send('presetBarState', state);
  }
}

/** For the playground, in the order of the parameter index. */
export const parameterNames = Object.values(parameters).map(({ name }) => name);
