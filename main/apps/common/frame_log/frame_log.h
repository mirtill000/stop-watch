/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace frame_log {

struct Game {
    std::string name;
    int framesPerSecond = 0;
    int slowestMs       = 0;
    // Of a picture, to the panel.
    int sendingUs = 0;
    // Of a picture, in the canvas. What is left is moves, sensors, touch and sound.
    int drawingUs = 0;
};

struct DrawingCost {
    std::uint32_t pictures     = 0;
    std::uint64_t microseconds = 0;

    int average() const
    {
        return pictures == 0 ? 0 : static_cast<int>(microseconds / pictures);
    }
};

// Counts the time until it goes away, only while the game is played.
class Timed {
public:
    Timed(DrawingCost& cost, bool counts) : _cost(counts ? &cost : nullptr), _from(std::chrono::steady_clock::now())
    {
    }
    ~Timed()
    {
        if (_cost != nullptr) {
            ++_cost->pictures;
            _cost->microseconds += static_cast<std::uint64_t>(
                std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - _from)
                    .count());
        }
    }
    Timed(const Timed&)            = delete;
    Timed& operator=(const Timed&) = delete;

private:
    DrawingCost* _cost;
    std::chrono::steady_clock::time_point _from;
};

inline constexpr std::size_t MaximumGames = 5;

// The last games played since the start, the newest first. For Check-up.
inline std::vector<Game>& games()
{
    static std::vector<Game> list;
    return list;
}

// Too short a game tells nothing.
inline void add(const char* name, std::uint32_t frames, std::uint32_t milliseconds, std::uint32_t slowest,
                int sendingUs, int drawingUs)
{
    if (milliseconds < 3000) {
        return;
    }
    auto& list = games();
    list.erase(std::remove_if(list.begin(), list.end(), [name](const Game& game) { return game.name == name; }),
               list.end());
    list.insert(list.begin(), {name, static_cast<int>(frames * 1000U / milliseconds), static_cast<int>(slowest),
                               sendingUs, drawingUs});
    if (list.size() > MaximumGames) {
        list.pop_back();
    }
}

}  // namespace frame_log
