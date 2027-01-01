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

#include <catch2/catch_session.hpp>
#include <juce_gui_extra/juce_gui_extra.h>

int main (int argc, char* argv[])
{
    // The processors use timers and async updates, which need a message manager
    juce::ScopedJuceInitialiser_GUI juceInitialiser;

    const auto result = Catch::Session().run (argc, argv);

    // jb::MessageOfTheDay uses detached threads, which might not be completely done when their result is available. Give
    // them a moment, so that they don't run into the destruction of static objects.
    juce::Thread::sleep (100);

    return result;
}
