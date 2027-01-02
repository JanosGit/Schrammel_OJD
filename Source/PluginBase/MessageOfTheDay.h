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

#pragma once

#include <future>
#include <thread>
#include <juce_core/juce_core.h>

namespace jb
{
/** Helper class to query a server for a message containing useful information for the user.

    This can be e.g. an update or a product announcement. Message objects are json files queried from the messageURL via
    GET request. A message object is expected to contain the following fields:

    - GeneralMessage (optional): A nested field. If it exists, the message notifies the user about something general like a
      new product. Has the following sub-fields:
      - Version: A unique message version number > 0. When the message object is updated on the server side, this number
        has to be increased to make sure that we can distinguish between old and new messages.
      - Text: The message text.
      - Link (optional): A link for the user to click for further information.
    - Update (optional): A nested field. If it exists, the message notifies the user about an update to that certain
      version. Has the following sub-fields:
      - Version: The new version available. Can be used to check if this instance is already updated.
      - Text: A text announcing the update.
      - Link: A link to the download website.
 */
class MessageOfTheDay
{
public:
    struct Message
    {
        const int64_t version;
        const juce::String text;
        const juce::URL link;

        Message (int64_t v, juce::String t, juce::URL l)
            : version (v),
              text (std::move (t)),
              link (std::move (l))
        {}
    };

    struct InfoAndUpdate
    {
        std::unique_ptr<Message> generalMessage;
        std::unique_ptr<Message> updateMessage;
    };

    MessageOfTheDay (juce::URL messageURL, int64_t pluginVersion)
        : url (std::move (messageURL)),
          currentPluginVersion (pluginVersion)
    {}

    /** Checks if there are new update and general messages available from the server.

        Only creates an update message object if the corresponding version is greater than the version of this instance.
        Only creates a general message object if the corresponding version is greater than the version number passed in.

        This function works async on a background thread and returns a future object which will be available somewhen in
        future. Check if either the generalMessage or updateMessage field of the returned struct is null, this will
        indicate that there was no such message.
     */
    std::future<InfoAndUpdate> checkForNewMessages (int64_t lastGeneralMessageVersion)
    {
        std::promise<InfoAndUpdate> promisedMessages;
        auto futureMessages = promisedMessages.get_future();

        // Start a background thread to ask the server for a message. It works with copies of all members it needs, since
        // this object might be deleted before the server has answered.
        std::thread ([promisedMsg = std::move (promisedMessages),
                      lastVersion = lastGeneralMessageVersion,
                      requestURL = url,
                      pluginVersion = currentPluginVersion]() mutable {
            if (auto stream = requestURL.createInputStream (juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)))
            {
                auto json = juce::JSON::parse (*stream);

                if (json.isVoid())
                {
                    promisedMsg.set_value (InfoAndUpdate());
                    return;
                }

                auto update = json.getProperty ("Update", juce::var());
                auto general = json.getProperty ("GeneralMessage", juce::var());

                InfoAndUpdate messages;

                if (! update.isVoid())
                {
                    int64_t updateVersion = static_cast<juce::int64> (update.getProperty ("Version", static_cast<juce::int64> (pluginVersion)));

                    if (updateVersion > pluginVersion && update.hasProperty ("Text") && update.hasProperty ("Link"))
                        messages.updateMessage = makeMessage (updateVersion, update);
                }

                if (! general.isVoid())
                {
                    int64_t generalMessageVersion = static_cast<juce::int64> (general.getProperty ("Version", static_cast<juce::int64> (lastVersion)));

                    if (generalMessageVersion > lastVersion && general.hasProperty ("Text"))
                        messages.generalMessage = makeMessage (generalMessageVersion, general);
                }

                promisedMsg.set_value (std::move (messages));
                return;
            }

            promisedMsg.set_value (InfoAndUpdate());
            return;
        }).detach();

        // The thread is detached and runs while we already return the handle to the future message
        return futureMessages;
    }

private:
    const juce::URL url;
    const int64_t currentPluginVersion;

    static std::unique_ptr<Message> makeMessage (int64_t version, const juce::var& v)
    {
        return std::make_unique<Message> (version,
                                          v.getProperty ("Text", juce::var()).toString(),
                                          v.getProperty ("Link", juce::var()).toString());
    }
};
} // namespace jb
