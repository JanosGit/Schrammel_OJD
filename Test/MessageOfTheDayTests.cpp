/*

This file is part of the Schrammel OJD audio plugin.
Copyright (C) 2020  Janos Buttgereit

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

#include <optional>
#include <catch2/catch_test_macros.hpp>
#include <juce_core/juce_core.h>
#include "PluginBase/MessageOfTheDay.h"

/** Accepts a single HTTP request on localhost and leaves it to the test when it's answered */
class SingleRequestServer
{
public:
    SingleRequestServer() { listening = listener.createListener (0, "127.0.0.1"); }

    bool isListening() const { return listening; }

    juce::URL getURL() const { return juce::URL ("http://127.0.0.1:" + juce::String (listener.getBoundPort()) + "/motd.json"); }

    /** Blocks until the request has arrived. Returns false if that takes too long */
    bool waitForRequest()
    {
        if (listener.waitUntilReady (true, 10000) != 1)
            return false;

        connection.reset (listener.waitForNextConnection());

        if (connection == nullptr || connection->waitUntilReady (true, 10000) != 1)
            return false;

        char request[4096];
        return connection->read (request, sizeof (request), false) > 0;
    }

    void answer (const juce::String& json)
    {
        const auto response = "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nConnection: close\r\nContent-Length: "
                              + juce::String (json.getNumBytesAsUTF8()) + "\r\n\r\n" + json;
        connection->write (response.toRawUTF8(), static_cast<int> (response.getNumBytesAsUTF8()));
    }

private:
    juce::StreamingSocket listener;
    std::unique_ptr<juce::StreamingSocket> connection;
    bool listening = false;
};

static const char* const updateToVersion200 = R"({ "Update": { "Version": 200, "Text": "New", "Link": "https://example.com" } })";

TEST_CASE ("Message of the day reports an update", "[MessageOfTheDay]")
{
    SingleRequestServer server;
    REQUIRE (server.isListening());

    jb::MessageOfTheDay messageOfTheDay (server.getURL(), 100);
    auto result = messageOfTheDay.checkForNewMessages (0);

    REQUIRE (server.waitForRequest());
    server.answer (updateToVersion200);

    REQUIRE (result.wait_for (std::chrono::seconds (10)) == std::future_status::ready);
    const auto messages = result.get();

    REQUIRE (messages.updateMessage != nullptr);
    CHECK (messages.updateMessage->version == 200);
    CHECK (messages.updateMessage->text == "New");
    CHECK (messages.generalMessage == nullptr);
}

// Known bug: the thread running the request accesses the members of the object that started it
TEST_CASE ("Message of the day can be deleted while a request is running", "[MessageOfTheDay][known-bug]")
{
    SingleRequestServer server;
    REQUIRE (server.isListening());

    // Reading freed memory doesn't fail reliably. So the deleted object is replaced by another one with a newer plugin
    // version at the same address: if the request still accesses its deleted owner, it finds the version of the new
    // object there and doesn't report the update. The memory is static, so it's valid even if the thread is late.
    static std::optional<jb::MessageOfTheDay> messageOfTheDay;

    messageOfTheDay.emplace (server.getURL(), 100);
    auto result = messageOfTheDay->checkForNewMessages (0);
    REQUIRE (server.waitForRequest());

    messageOfTheDay.reset();
    messageOfTheDay.emplace (server.getURL(), 300);
    server.answer (updateToVersion200);

    REQUIRE (result.wait_for (std::chrono::seconds (10)) == std::future_status::ready);
    CHECK (result.get().updateMessage != nullptr);

    messageOfTheDay.reset();
}
