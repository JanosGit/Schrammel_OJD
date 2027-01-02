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

import type { getSliderState } from '@juce-framework/webview';
import { parameterIndexAttribute } from './ParameterIndex';

type SliderState = ReturnType<typeof getSliderState>;

/** The angles of the minimum and maximum value, 0° being 12 o'clock. */
const startAngleDegrees = -135;
const endAngleDegrees = 135;

/** Mouse travel in pixels for the full value range, like juce::Slider's default mouse drag sensitivity. */
const pixelsForFullRange = 250;

/** How long the value popup stays after the last mouse move over the knob, like juce::Slider's default. */
const popupHoverTimeoutMs = 2000;

/** How long hovering doesn't bring the popup back after a drag has ended, as in juce::Slider. */
const popupPauseAfterDragMs = 250;

/**
 * A rotary knob drawn by an SVG group, connected to a WebSliderRelay on the C++ side.
 *
 * This is the web counterpart of a juce::Slider with RotaryHorizontalVerticalDrag style plus its
 * SliderParameterAttachment: the SliderState object plays the role of the attachment, the SVG group the role
 * of the LookAndFeel's drawRotarySlider.
 *
 * The knob deliberately has no CSS transition: it has to follow mouse drags and host automation without lag.
 */
export class RotaryKnob {
  /** An inner group that wraps the knob's content, so rotating it doesn't touch the outer group's position. */
  private readonly rotator: SVGGElement;
  private readonly centreX: number;
  private readonly centreY: number;
  private readonly radius: number;

  private dragStart: { x: number; y: number; value: number } | null = null;

  /** The popup element is shared by all knobs, so each knob remembers if it's the one showing it. */
  private isShowingPopup = false;
  private popupTimer: number | undefined;
  private lastDragEnd = -Infinity;

  constructor(
    private readonly state: SliderState,
    private readonly knob: SVGGElement,
    private readonly popup: HTMLElement,
  ) {
    // Move all children of the knob group into a new inner group. Rotating the inner group with an SVG transform
    // keeps the translate() of the outer group from pedal.svg intact.
    this.rotator = document.createElementNS('http://www.w3.org/2000/svg', 'g');
    this.rotator.append(...Array.from(knob.childNodes));
    knob.append(this.rotator);

    // The rotation centre, in the outer group's own coordinates. getBBox() is like Component::getLocalBounds()
    // for the painted content.
    const box = this.rotator.getBBox();
    this.centreX = box.x + box.width / 2;
    this.centreY = box.y + box.height / 2;
    this.radius = box.height / 2;

    knob.classList.add('rotary-knob');

    // Pointer events are mouse and touch events in one API. They correspond to Component::mouseDown etc.
    knob.addEventListener('pointerdown', (e) => this.onPointerDown(e));
    knob.addEventListener('pointermove', (e) => this.onPointerMove(e));
    knob.addEventListener('pointerup', (e) => this.onPointerUp(e));
    knob.addEventListener('pointercancel', (e) => this.onPointerUp(e));
    knob.addEventListener('pointerleave', () => this.hidePopup()); // Component::mouseExit
    knob.addEventListener('wheel', (e) => this.onWheel(e), { passive: false });

    // Like a juce::AudioProcessorParameter::Listener: called when the value changes on the C++ side, e.g. by
    // host automation, a preset change or the user moving the knob.
    state.valueChangedEvent.addListener(() => this.update());
    state.propertiesChangedEvent.addListener(() => {
      knob.setAttribute(parameterIndexAttribute, String(state.properties.parameterIndex));
      this.update();
    });

    this.update();
  }

  private update(): void {
    const value = this.state.getNormalisedValue();
    const angle = startAngleDegrees + value * (endAngleDegrees - startAngleDegrees);

    this.rotator.setAttribute('transform', `rotate(${angle} ${this.centreX} ${this.centreY})`);

    if (this.isShowingPopup) this.updatePopup();
  }

  private setNormalisedValue(value: number): void {
    this.state.setNormalisedValue(Math.min(1, Math.max(0, value)));

    // Outside the plugin, e.g. in a browser on the Vite dev server, there's no C++ side that sends the new value
    // back. Notify the listeners of this state right away instead.
    this.state.valueChangedEvent.callListeners();
  }

  private onPointerDown(e: PointerEvent): void {
    if (e.button !== 0) return;

    // Like a JUCE component, keep getting the move and up events while the mouse is outside the knob
    this.knob.setPointerCapture(e.pointerId);
    this.dragStart = { x: e.clientX, y: e.clientY, value: this.state.getNormalisedValue() };

    // Corresponds to beginChangeGesture() on the parameter
    this.state.sliderDragStarted();
    this.showPopup();
    e.preventDefault();
  }

  private onPointerMove(e: PointerEvent): void {
    if (this.dragStart === null) {
      // Just hovering, the counterpart of Component::mouseMove
      if (e.timeStamp - this.lastDragEnd > popupPauseAfterDragMs) this.showPopup(popupHoverTimeoutMs);
      return;
    }

    // Moving right or up increases the value, as with RotaryHorizontalVerticalDrag
    const distance = e.clientX - this.dragStart.x - (e.clientY - this.dragStart.y);
    this.setNormalisedValue(this.dragStart.value + distance / pixelsForFullRange);
  }

  private onPointerUp(e: PointerEvent): void {
    if (this.dragStart === null) return;

    this.knob.releasePointerCapture(e.pointerId);
    this.dragStart = null;
    this.lastDragEnd = e.timeStamp;

    // Corresponds to endChangeGesture() on the parameter
    this.state.sliderDragEnded();
    this.hidePopup();
  }

  private onWheel(e: WheelEvent): void {
    // Keep the page itself from scrolling
    e.preventDefault();

    this.state.sliderDragStarted();
    this.setNormalisedValue(this.state.getNormalisedValue() - e.deltaY * 0.001);
    this.state.sliderDragEnded();
  }

  /** Shows the value popup like juce::Slider::setPopupDisplayEnabled. Without a timeout it stays until hidden. */
  private showPopup(timeoutMs?: number): void {
    window.clearTimeout(this.popupTimer);
    if (timeoutMs !== undefined) this.popupTimer = window.setTimeout(() => this.hidePopup(), timeoutMs);

    this.isShowingPopup = true;
    this.popup.hidden = false;
    this.updatePopup();
  }

  private hidePopup(): void {
    window.clearTimeout(this.popupTimer);
    if (!this.isShowingPopup) return;

    this.isShowingPopup = false;
    this.popup.hidden = true;
  }

  private updatePopup(): void {
    this.popup.textContent = this.state.getScaledValue().toFixed(2);

    // Point to the bottom of the knob's circle. This is calculated from the outer group, which never rotates.
    // getBoundingClientRect() wouldn't work here: it returns the box around the rotated content, which changes its
    // size with the angle. getScreenCTM() is the AffineTransform from the group's coordinates to the window's.
    const toWindow = this.knob.getScreenCTM();
    if (toWindow === null) return;

    const target = new DOMPoint(this.centreX, this.centreY + this.radius).matrixTransform(toWindow);
    this.popup.style.left = `${target.x}px`;
    this.popup.style.top = `${target.y}px`;
  }
}
