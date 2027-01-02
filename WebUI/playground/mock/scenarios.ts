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

import type { Message } from '../../src/MessageOfTheDay';

/**
 * The situations the playground can simulate.
 *
 * They are passed to the mock as the query of the page's address, e.g. `/?message=update&presets=many`. An option that is
 * missing or unknown falls back to the first entry of its list.
 */
export interface Scenario {
  message: string;
  presets: string;
  save: string;
}

interface Choice<T> {
  label: string;
  value: T;
}

const welcomeText = `Welcome!

Thanks for downloading the OJD. It's a completely free and open source distortion plugin, modeled after a well known analogue guitar effects pedal.

For best sounding results, I suggest you to put this somewhere before your guitar amp (plugin) and before reverb, delay and modulation plugins, just as you would place a real pedal on your pedal board. Being creative and using it somewhere else in your chain is possible too but be prepared that this will cause a lot of sharp high frequencies.

There are two basic sound characteristics you can select with the upper mid slide switch. The LP mode gives you a warmer tone with slightly less gain, the HP mode boost some higher frequencies, leading to a more aggressive distortion with some more gain. Just play around with the knobs until you find a setting you like. So, let's go!`;

const website = 'https://schrammel.io';

/** What getMessageToShow in Source/OJDMessageOfTheDay.cpp can return. `undefined` means that there's no message. */
export const messages: Record<string, Choice<Message | undefined>> = {
  none: { label: 'None', value: undefined },
  welcome: { label: 'Welcome (first start)', value: { text: welcomeText, link: website } },
  update: {
    label: 'Update available',
    value: {
      text: 'OJD Update Available\nInstalled version: 0.9.9\n\nVersion 1.0.0 comes with a completely new user interface.',
      link: website,
    },
  },
  info: { label: 'Info', value: { text: 'Info\n\nThere is some news about the OJD.', link: website } },
  noLink: { label: 'Info without a link', value: { text: 'Info\n\nThis message has no link.', link: '' } },
  long: {
    label: 'Very long text',
    value: { text: `Info\n\n${[welcomeText, welcomeText, welcomeText].join('\n\n')}`, link: website },
  },
};

const fewPresets = ['Clean Boost', 'Crunch', 'Lead'];

export const presetLists: Record<string, Choice<string[]>> = {
  few: { label: 'A few', value: fewPresets },
  none: { label: 'None', value: [] },
  many: { label: 'Many', value: Array.from({ length: 60 }, (_, i) => `Preset ${String(i + 1).padStart(2, '0')}`) },
  long: {
    label: 'Long names',
    value: [
      'A preset with a name that is much longer than the space in the preset bar and the menu',
      'AnotherVeryLongNameThatHasNoSpacesAtAllSoItCannotBeWrappedAnywhere',
      ...fewPresets,
    ],
  },
};

/** The error message for saving a preset, an empty string if it works. */
export const saveResults: Record<string, Choice<string>> = {
  works: { label: 'Works', value: '' },
  fails: { label: 'Fails', value: "The preset file couldn't be written" },
};

function validKey(choices: Record<string, unknown>, key: string | null): string {
  const keys = Object.keys(choices);
  return key !== null && keys.includes(key) ? key : keys[0];
}

/** Reads the scenario from the query of an address, i.e. from `location.search`. */
export function parseScenario(query: string): Scenario {
  const parameters = new URLSearchParams(query);

  return {
    message: validKey(messages, parameters.get('message')),
    presets: validKey(presetLists, parameters.get('presets')),
    save: validKey(saveResults, parameters.get('save')),
  };
}
