#include <catch2/catch.hpp>

#include "slic3r/GUI/TicketLoginGuard.hpp"

using Slic3r::GUI::TicketLoginGuard;
using namespace std::chrono_literals;

TEST_CASE("Duplicate login callbacks share the applied ticket outcome", "[ticket_login]")
{
    TicketLoginGuard logins;
    const auto started_at = TicketLoginGuard::Clock::time_point{};
    const std::string ticket = "test-ticket";
    const bool success = GENERATE(false, true);
    std::vector<bool> received;
    const auto record = [&received](bool success) { received.push_back(success); };
    std::size_t expected_callbacks = 1;

    SECTION("A browser starts the exchange")
    {
        REQUIRE(logins.try_begin(ticket, record, started_at));
        ++expected_callbacks;
    }
    SECTION("An embedded login starts the exchange without a browser callback")
    {
        REQUIRE(logins.try_begin(ticket, {}, started_at));
    }

    CHECK_FALSE(logins.try_begin(ticket, record, started_at + 10min));
    CHECK(received.empty());

    logins.finish(ticket, success, started_at + 10min);
    CHECK(received == std::vector<bool>(expected_callbacks, success));

    received.clear();
    CHECK_FALSE(logins.try_begin(ticket, record, started_at + 14min));
    CHECK(received == std::vector<bool>{success});

    received.clear();
    CHECK(logins.try_begin(ticket, record, started_at + 15min));
    CHECK(received.empty());
}

TEST_CASE("Ticket completion callbacks can look up the result", "[ticket_login]")
{
    TicketLoginGuard logins;
    REQUIRE(logins.try_begin("test-ticket", [&logins](bool success) {
        CHECK(success);
        CHECK_FALSE(logins.try_begin("test-ticket", [](bool cached) { CHECK(cached); }));
    }));
    logins.finish("test-ticket", true);
}
