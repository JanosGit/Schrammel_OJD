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
 * The editor shows one of three views.
 *
 * This is what an enum class would be in C++, as a TypeScript union type of strings.
 */
export type View = 'pedal' | 'settings' | 'message';

/**
 * Sets the data-view attribute of the body.
 *
 * All the rest, i.e. showing the view and moving the pedal aside, is done by the rules for body[data-view=…] in
 * style.css.
 */
export function showView(view: View): void {
  document.body.dataset.view = view;
}

export function currentView(): View {
  return document.body.dataset.view as View;
}
