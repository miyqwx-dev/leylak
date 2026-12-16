#pragma once

#include "nanovg.h"
#include <algorithm>
#include <cmath>

// the colours of material 3, made from one hue like monet does: a tonal
// palette for each role, where the tone is the L of cie lab.
namespace sphaira::ui::menu::homebrew::theme {

inline auto Tone(float hue, float chroma, float tone) -> NVGcolor {
    const auto convert = [&](float c, float* out) {
        const float h = hue * 3.14159265f / 180, fy = (tone + 16) / 116;
        const float fx = fy + c * std::cos(h) / 500, fz = fy - c * std::sin(h) / 200;
        const auto inverse = [](float t) { return t > 6.f / 29 ? t * t * t : 3 * 36.f / 841 * (t - 4.f / 29); };
        const float x = .95047f * inverse(fx), y = inverse(fy), z = 1.08883f * inverse(fz);
        const float linear[]{
            3.2406f * x - 1.5372f * y - .4986f * z,
            -.9689f * x + 1.8758f * y + .0415f * z,
            .0557f * x - .2040f * y + 1.0570f * z,
        };
        bool fits = true;
        for (int i = 0; i < 3; i++) {
            fits &= linear[i] > -.002f && linear[i] < 1.002f;
            const float v = std::clamp(linear[i], 0.f, 1.f);
            out[i] = v <= .0031308f ? v * 12.92f : 1.055f * std::pow(v, 1 / 2.4f) - .055f;
        }
        return fits;
    };
    float rgb[3];
    // less colourful, until the screen can show it.
    while (!convert(chroma, rgb) && chroma > .5f) chroma -= 1;
    return nvgRGBf(rgb[0], rgb[1], rgb[2]);
}

struct Lch { float hue, chroma, tone; };

inline auto ToLch(int r, int g, int b) -> Lch {
    const auto linear = [](int v) {
        const float f = v / 255.f;
        return f <= .04045f ? f / 12.92f : std::pow((f + .055f) / 1.055f, 2.4f);
    };
    const auto f = [](float v) { return v > 216.f / 24389 ? std::cbrt(v) : (v * 24389 / 27 + 16) / 116; };
    const float lr = linear(r), lg = linear(g), lb = linear(b);
    const float x = f((.4124f * lr + .3576f * lg + .1805f * lb) / .95047f);
    const float y = f(.2126f * lr + .7152f * lg + .0722f * lb);
    const float z = f((.0193f * lr + .1192f * lg + .9505f * lb) / 1.08883f);
    const float a = 500 * (x - y), c = 200 * (y - z), hue = std::atan2(c, a) * 180 / 3.14159265f;
    return {hue < 0 ? hue + 360 : hue, std::hypot(a, c), 116 * y - 16};
}

struct Scheme {
    NVGcolor primary, on_primary, primary_box, on_primary_box;
    NVGcolor second_box, on_second_box, third, third_box, on_third_box;
    NVGcolor surface, low, box, high, highest;
    NVGcolor ink, soft, outline, inverse, on_inverse;
    float hue{-1};
    bool night{};
};

inline auto MakeScheme(float hue, bool night) -> Scheme {
    const auto p = [&](float t) { return Tone(hue, 36, t); };
    const auto s = [&](float t) { return Tone(hue, 15, t); };
    const auto t3 = [&](float t) { return Tone(hue + 60, 24, t); };
    const auto n = [&](float t) { return Tone(hue, 11, t); };
    const auto v = [&](float t) { return Tone(hue, 12, t); };
    Scheme c;
    if (night) {
        c = {p(80), p(20), p(30), p(90), s(30), s(90), t3(80), t3(30), t3(90),
            n(7), n(11), n(14), n(18), n(23), n(91), v(80), v(45), n(90), n(20)};
    } else {
        c = {p(42), p(100), p(90), p(15), s(90), s(15), t3(42), t3(90), t3(15),
            n(98), n(96), n(94), n(91), n(88), n(10), v(32), v(65), n(20), n(95)};
    }
    c.hue = hue;
    c.night = night;
    return c;
}

} // namespace sphaira::ui::menu::homebrew::theme
