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

import { getNativeFunction } from '@juce-framework/webview';
import { showView } from './Views';

/** The object created by OJDWebEditor::pollMessageOfTheDay(). */
export interface Message {
  text: string;
  link: string;
}

/**
 * Asks the C++ side for a message to show, e.g. the welcome message or an update notice.
 *
 * getNativeFunction returns a function that calls the C++ function registered with withNativeFunction. The answer comes
 * later, so it returns a Promise, similar to a std::future. `await` pauses this function until the result is there,
 * without blocking the page, so the UI stays responsive in the meantime.
 */
export async function showMessageOfTheDay(): Promise<void> {
  document.getElementById('message-ok')!.addEventListener('click', () => showView('pedal'));

  const getMessage = getNativeFunction('getMessageOfTheDay');
  const message = (await getMessage()) as Message | null | undefined;

  if (!message) return;

  // The text comes from a server. textContent shows it as plain text, innerHTML would interpret it as markup.
  document.getElementById('message-text')!.textContent = message.text;

  // OJDWebEditor opens links to other pages in the default browser, see pageAboutToLoad. The link is optional, and
  // anything but a web address, like javascript:…, is ignored.
  const link = document.querySelector<HTMLAnchorElement>('#message-link')!;
  const hasLink = /^https?:\/\//i.test(message.link);
  link.hidden = !hasLink;
  if (hasLink) link.href = message.link;

  showView('message');
}
