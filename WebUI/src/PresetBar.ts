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

import { getNativeFunction } from '@juce-framework/webview';

/** The object created by OJDWebEditor::sendPresetBarState(). */
export interface PresetBarState {
  presets: string[];
  currentPreset: string;
  isModified: boolean;
  canUndo: boolean;
  canRedo: boolean;
}

let state: PresetBarState = { presets: [], currentPreset: '', isModified: false, canUndo: false, canRedo: false };

const presetBar = document.getElementById('preset-bar')!;
const menuButton = document.querySelector<HTMLButtonElement>('#preset-menu-button')!;
const menu = document.getElementById('preset-menu')!;
const undoButton = document.querySelector<HTMLButtonElement>('#undo-button')!;
const redoButton = document.querySelector<HTMLButtonElement>('#redo-button')!;
const saveDialog = document.querySelector<HTMLFormElement>('#save-dialog')!;
const saveName = document.querySelector<HTMLInputElement>('#save-name')!;
const saveError = document.getElementById('save-error')!;
const saveOk = document.querySelector<HTMLButtonElement>('#save-ok')!;

/**
 * Sets up the bar at the top: the preset menu and the buttons to save a preset, undo and redo.
 *
 * The presets and the undo history are managed in C++. The bar only sends events for what the user does. OJDWebEditor
 * answers with a presetBarState event each time something has changed, whatever the reason was.
 */
export function setupPresetBar(): void {
  const { backend } = window.__JUCE__;

  updateMenuItems();
  setupPresetMenu();
  setupSaveDialog();
  undoButton.addEventListener('click', () => backend.emitEvent('undo', {}));
  redoButton.addEventListener('click', () => backend.emitEvent('redo', {}));

  backend.addEventListener('presetBarState', (newState) => {
    const oldState = state;
    state = newState as PresetBarState;
    showState();

    // Automation can change the state many times per second. Replacing the menu items each time would make them lose
    // clicks and the keyboard focus.
    const menuHasChanged =
      state.currentPreset !== oldState.currentPreset ||
      state.presets.length !== oldState.presets.length ||
      state.presets.some((name, i) => name !== oldState.presets[i]);

    if (menuHasChanged) updateMenuItems();
  });

  // Events sent before the listener above was added are lost, so ask for the initial state now
  backend.emitEvent('presetBarReady', {});
}

function showState(): void {
  document.getElementById('preset-name')!.textContent = (state.isModified ? '***' : '') + state.currentPreset;
  undoButton.disabled = !state.canUndo;
  redoButton.disabled = !state.canRedo;
}

function updateMenuItems(): void {
  // Preset names are file names. textContent shows them as plain text, innerHTML would interpret them as markup.
  const items = state.presets.map((name) => {
    const item = document.createElement('button');
    item.type = 'button';
    item.textContent = name;
    item.setAttribute('role', 'menuitemradio');
    item.setAttribute('aria-checked', String(name === state.currentPreset));
    item.addEventListener('click', () => {
      closeMenu();
      window.__JUCE__.backend.emitEvent('loadPreset', { name });
    });
    return item;
  });

  // Setting the text removes the old items
  menu.textContent = items.length > 0 ? '' : '(no presets)';
  menu.append(...items);
}

/**
 * Sets up the preset menu, which is a part of the page instead of a <select> element.
 *
 * That would open a native menu of the operating system, which looks different on each platform, and wouldn't allow to
 * select the current preset again to discard changes.
 */
function setupPresetMenu(): void {
  menuButton.addEventListener('click', () => {
    if (menu.hidden) openMenu();
    else closeMenu();
  });

  // Close the menu when the user clicks anywhere else, in the page or outside of the plugin window
  document.addEventListener('pointerdown', (e) => {
    const target = e.target as Node;
    if (!menu.contains(target) && !menuButton.contains(target)) closeMenu();
  });
  window.addEventListener('blur', closeMenu);

  for (const element of [menuButton, menu]) element.addEventListener('keydown', handleMenuKey);
}

function openMenu(): void {
  menu.hidden = false;
  menuButton.setAttribute('aria-expanded', 'true');
  menu.querySelector('[aria-checked=true]')?.scrollIntoView({ block: 'nearest' });
}

function closeMenu(): void {
  menu.hidden = true;
  menuButton.setAttribute('aria-expanded', 'false');
}

function handleMenuKey(e: KeyboardEvent): void {
  if (e.key === 'Escape' && !menu.hidden) {
    closeMenu();
    menuButton.focus();
  } else if (e.key === 'ArrowDown' || e.key === 'ArrowUp') {
    const isDown = e.key === 'ArrowDown';
    const items = [...menu.querySelectorAll('button')];
    const focused = items.indexOf(document.activeElement as HTMLButtonElement);

    openMenu();
    if (focused >= 0) items[focused + (isDown ? 1 : -1)]?.focus();
    else (menu.querySelector<HTMLButtonElement>('[aria-checked=true]') ?? items[0])?.focus();
  } else {
    return;
  }

  // Don't scroll the menu in addition
  e.preventDefault();
}

function setupSaveDialog(): void {
  const savePreset = getNativeFunction('savePreset');

  // The error is about the old name, so remove it as soon as the name changes
  const nameChanged = () => {
    saveOk.disabled = saveName.value.trim() === '';
    saveError.textContent = '';
  };

  const close = () => {
    saveDialog.hidden = true;
    presetBar.inert = false;
  };

  document.getElementById('save-preset-button')!.addEventListener('click', () => {
    saveName.value = state.currentPreset;
    nameChanged();
    saveDialog.hidden = false;
    presetBar.inert = true;
    saveName.select();
  });

  saveName.addEventListener('input', nameChanged);
  document.getElementById('save-cancel')!.addEventListener('click', close);

  saveDialog.addEventListener('keydown', (e) => {
    if (e.key === 'Escape') close();
  });

  // Sent by the OK button as well as by the return key
  saveDialog.addEventListener('submit', async (e) => {
    // By default, a browser sends the content of a form to a server and loads the answer as a new page
    e.preventDefault();

    // C++ decides if the name is allowed. If not, the dialog stays open, so that the user can correct the name.
    const error = (await savePreset(saveName.value.trim())) as string;

    if (error) {
      saveError.textContent = error;
      saveName.focus();
    } else {
      close();
    }
  });
}
