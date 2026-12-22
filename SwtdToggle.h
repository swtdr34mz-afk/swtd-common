/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (swtd-common) */
/* The miniature toggle switch of all plugins: modelled and lit as a solid beforehand (toggle/toggle.c), here only
 * brought to size. A plugin puts one of the two sheets into its binary data: common/toggle/toggle-dark.png (dark
 * hardware: dark panels with dark parts, and light panels, where nickel would vanish) or common/toggle/toggle-chrome.png
 * (bright nickel: coloured and black panels), keeps a
 *     juce::SharedResourcePointer<swtd::ToggleSheet> toggles;        (freed with the last window)
 * and paints with
 *     toggles->load(BinaryData::toggledark_png, BinaryData::toggledark_pngSize);
 *     toggles->draw(g, centre, 1.0f, swtd::ToggleSheet::way(position, positions, vertical), variant);
 * At size 1 the washer is 20.4 points wide, a lever reaches 18 points from the centre and its shadow fades out within
 * 25: the component should be 52 x 52 points (times size) or the shadow is cut off. */
#pragma once
#include <juce_graphics/juce_graphics.h>
#include <map>
#include <tuple>
namespace swtd
{
struct ToggleSheet
{
    enum Way { UP, DOWN, LEFT, RIGHT, MIDDLE };
    static constexpr int VARIANTS = 4;

    /* position 0 is up (or left), the last one down (or right), the middle one of three stands straight */
    static int way(int position, int positions, bool vertical)
    {
        if (2 * position == positions - 1) return MIDDLE;
        return (vertical ? UP : LEFT) + (2 * position > positions - 1 ? 1 : 0);
    }
    void load(const void *png, int size)
    {
        if (!sheet.isValid())
            sheet = juce::ImageFileFormat::loadFrom(png, (size_t)size).convertedToFormat(juce::Image::ARGB);
    }
    /* the lamp stands at the upper left; a panel whose lamp stands at the right or below says so: the picture is mirrored */
    void draw(juce::Graphics &g, juce::Point<float> centre, float size, int w, int variant, bool lampRight = false, bool lampBelow = false)
    {
        if (!sheet.isValid()) return;
        if (lampRight && (w == LEFT || w == RIGHT)) w = LEFT + RIGHT - w;
        if (lampBelow && (w == UP || w == DOWN)) w = UP + DOWN - w;
        const float side = CELL * size;
        const int px = juce::jlimit(8, C, juce::roundToInt(side * g.getInternalContext().getPhysicalPixelScaleFactor()));
        const auto key = std::make_tuple(w, variant & (VARIANTS - 1), px);
        auto it = cells.find(key);
        if (it == cells.end()) {
            if (cells.size() > 160) cells.clear();                         /* (a window dragged through many sizes) */
            it = cells.emplace(key, scaled(w, variant & (VARIANTS - 1), px)).first;
        }
        juce::Graphics::ScopedSaveState ss(g);
        g.setOpacity(1.0f);
        if (lampRight || lampBelow) g.addTransform(juce::AffineTransform::scale(lampRight ? -1.0f : 1.0f, lampBelow ? -1.0f : 1.0f, centre.x, centre.y));
        g.drawImage(it->second, juce::Rectangle<float>(side, side).withCentre(centre));
    }

private:
    static constexpr int C = 208;                                          /* (a cell of the sheet, in pixels) */
    static constexpr float CELL = 52.0f;
    mutable juce::Image sheet;                                             /* (BitmapData asks for a non-const one, to read too) */
    std::map<std::tuple<int, int, int>, juce::Image> cells;

    /* each pixel the mean of all it covers: the sheet is about four times the size, a plain resize would flicker */
    juce::Image scaled(int w, int variant, int px) const
    {
        juce::Image out(juce::Image::ARGB, px, px, true, juce::SoftwareImageType());
        const juce::Image::BitmapData in(sheet, w * C, variant * C, C, C, juce::Image::BitmapData::readOnly);
        juce::Image::BitmapData to(out, juce::Image::BitmapData::writeOnly);
        const float k = (float)C / (float)px;
        for (int y = 0; y < px; y++)
            for (int x = 0; x < px; x++) {
                const float x0 = (float)x * k, x1 = x0 + k, y0 = (float)y * k, y1 = y0 + k;
                float s[4] = {}, all = 0.0f;
                for (int j = (int)y0; j < juce::jmin(C, (int)std::ceil(y1)); j++)
                    for (int i = (int)x0; i < juce::jmin(C, (int)std::ceil(x1)); i++) {
                        const float a = (juce::jmin(x1, (float)i + 1.0f) - juce::jmax(x0, (float)i)) * (juce::jmin(y1, (float)j + 1.0f) - juce::jmax(y0, (float)j));
                        if (a <= 0.0f) continue;
                        const auto &p = *reinterpret_cast<const juce::PixelARGB *>(in.getPixelPointer(i, j));   /* (premultiplied: the edges stay clean) */
                        s[0] += a * p.getAlpha(); s[1] += a * p.getRed(); s[2] += a * p.getGreen(); s[3] += a * p.getBlue();
                        all += a;
                    }
                const float n = 1.0f / juce::jmax(1e-6f, all);
                auto b = [&](int c) { return (juce::uint8)juce::jlimit(0, 255, juce::roundToInt(s[c] * n)); };
                reinterpret_cast<juce::PixelARGB *>(to.getPixelPointer(x, y))->setARGB(b(0), b(1), b(2), b(3));
            }
        return out;
    }
};
} // namespace swtd
