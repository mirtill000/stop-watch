#pragma once

#include <cstdio>
#include <M5GFX.h>
#include <apps/common/gfx/canvas.h>
#include <array>
#include <cstdint>
#include <vector>

namespace screensaver {

// A painting of 114 x 114 pixels, as large as the glass, displayed on the same 3x grid as the cat.
class CatGarden {
public:
    static constexpr int Cells = 114;
    enum class Season { Autumn, Spring, Summer, Winter };
    explicit CatGarden(Season season = Season::Autumn) : _season(season)
    {
    }
    Season season() const
    {
        return _season;
    }
    void init(std::uint32_t now);
    bool update(std::uint32_t now);
    void draw(gfx::Canvas& canvas) const;
    void drawDust(gfx::Canvas& canvas, bool foreground) const;

private:
    Season _season;
    std::uint32_t color(std::uint32_t autumn) const;
    struct Dust {
        float x, y, age, life, speed, phase;
        int draw_x = 0;
        int draw_y = 0;
        int alpha  = 0;
    };
    void resetDust(Dust& dust, bool stagger);
    std::array<Dust, 28> _dust{};
    std::uint32_t _last_dust_tick = 0;
    struct Plant {
        int x;
        int y;
        bool flower;
        bool gold;
        std::uint32_t phase;
        std::uint32_t period;
        int sway             = 0;
        std::uint32_t petals = 0xD9CF9E;
        std::uint32_t center = 0xB89A59;
    };
    std::vector<Plant> _plants;
    void rect(int x, int y, int w, int h, std::uint32_t color);
    std::array<std::uint16_t, Cells * Cells> _pixels{};
};

}  // namespace screensaver
