#pragma once

#include <chrono>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace Slic3r { namespace GUI {

// A ticket has one exchange and one UI application. Callbacks observe the
// outcome of that attempt, including failures, for five minutes.
class TicketLoginGuard
{
public:
    using Clock = std::chrono::steady_clock;
    using OnComplete = std::function<void(bool)>;

    bool try_begin(const std::string& ticket, OnComplete on_complete, Clock::time_point now = Clock::now())
    {
        if (ticket.empty()) {
            if (on_complete) on_complete(false);
            return false;
        }

        std::optional<bool> result;
        bool started;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            for (auto it = m_tickets.begin(); it != m_tickets.end();) {
                if (it->second.result.has_value() && it->second.expires_at <= now)
                    it = m_tickets.erase(it);
                else
                    ++it;
            }
            auto [it, inserted] = m_tickets.try_emplace(ticket);
            started = inserted;
            result = it->second.result;
            if (!result.has_value() && on_complete)
                it->second.callbacks.push_back(std::move(on_complete));
        }
        if (result.has_value() && on_complete)
            on_complete(*result);
        return started;
    }

    void finish(const std::string& ticket, bool success, Clock::time_point now = Clock::now())
    {
        std::vector<OnComplete> callbacks;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            auto it = m_tickets.find(ticket);
            if (it == m_tickets.end() || it->second.result.has_value())
                return;
            it->second.result = success;
            it->second.expires_at = now + std::chrono::minutes(5);
            callbacks = std::move(it->second.callbacks);
        }
        for (const auto& callback : callbacks)
            callback(success);
    }

private:
    struct Attempt {
        std::optional<bool> result;
        Clock::time_point expires_at;
        std::vector<OnComplete> callbacks;
    };

    std::mutex m_mutex;
    std::unordered_map<std::string, Attempt> m_tickets;
};

}} // namespace Slic3r::GUI
