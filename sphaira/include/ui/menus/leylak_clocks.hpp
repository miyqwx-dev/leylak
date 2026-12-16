#pragma once

// made by leylak_saat.py: the digits of the clocks of the lock screen are images
// in romfs:/leylak, where the brightness is the alpha.
namespace sphaira::ui::menu::homebrew::clocks {

struct Face {
    const char* id;
    const char* name;
    // the width of a cell, and of the ten digits and the colon.
    int cell;
    int widths[11];
};

constexpr int COLS = 4, ROWS = 3, CELL_H = 298, PAD = 14, INK = 270;
constexpr int THUMB_W = 252, THUMB_H = 120, THUMB_COLS = 8, THUMB_ROWS = 5;

constexpr Face FACES[]{
    {"metro", "Metro", 217, {189, 152, 189, 189, 189, 189, 189, 189, 189, 189, 82}},
    {"inflate", "Şişme", 223, {195, 161, 195, 195, 195, 195, 195, 195, 195, 195, 96}},
    {"manrope", "Manrope", 264, {236, 157, 214, 209, 219, 211, 223, 192, 221, 223, 124}},
    {"oxanium", "Oxanium", 254, {226, 226, 226, 226, 226, 226, 226, 226, 226, 226, 109}},
    {"bodonimoda", "Bodoni", 246, {218, 164, 198, 188, 212, 176, 203, 179, 198, 202, 86}},
    {"doto", "Doto", 261, {233, 233, 233, 233, 233, 233, 233, 233, 233, 233, 233}},
    {"caveat", "Caveat", 264, {225, 222, 230, 224, 236, 218, 210, 222, 234, 230, 121}},
    {"courierprime", "Courier Prime", 295, {267, 267, 267, 267, 267, 267, 267, 267, 267, 267, 267}},
    {"syne", "Syne", 252, {224, 120, 184, 187, 212, 206, 203, 187, 199, 205, 96}},
    {"bricolagegrotesque", "Bricolage", 266, {233, 121, 216, 222, 238, 221, 232, 195, 238, 236, 99}},
    {"synemono", "Syne Mono", 250, {222, 222, 222, 222, 222, 222, 222, 222, 222, 222, 222}},
    {"majormonodisplay", "Major Mono", 302, {274, 274, 274, 274, 274, 274, 274, 274, 274, 274, 274}},
    {"spacemono", "Space Mono", 254, {226, 226, 226, 226, 226, 226, 226, 226, 226, 226, 226}},
    {"fjallaone", "Fjalla", 197, {165, 128, 151, 156, 169, 158, 161, 130, 160, 161, 76}},
    {"grandstander", "Grandstander", 267, {209, 156, 191, 198, 211, 218, 222, 194, 239, 205, 108}},
    {"bevan", "Bevan", 294, {266, 187, 243, 247, 259, 247, 261, 240, 266, 261, 120}},
    {"gasoekone", "Gasoek", 268, {240, 240, 240, 240, 240, 240, 240, 240, 240, 240, 96}},
    {"blackopsone", "Black Ops", 340, {304, 236, 297, 303, 282, 304, 304, 263, 312, 304, 149}},
    {"sairastencilone", "Saira Stencil", 285, {251, 153, 233, 232, 249, 239, 252, 219, 257, 252, 125}},
    {"monofett", "Monofett", 263, {235, 235, 235, 235, 235, 235, 235, 235, 235, 235, 175}},
    {"vt323", "VT323", 221, {193, 193, 193, 193, 193, 193, 193, 193, 193, 193, 193}},
    {"micro5", "Micro 5", 244, {216, 162, 216, 216, 216, 216, 216, 216, 216, 216, 108}},
    {"jersey20", "Jersey 20", 244, {202, 135, 216, 216, 202, 216, 216, 202, 216, 216, 94}},
    {"handjet", "Handjet", 200, {172, 172, 172, 172, 172, 172, 172, 172, 172, 172, 74}},
    {"rubikbubbles", "Rubik Bubbles", 284, {250, 194, 246, 247, 256, 240, 242, 221, 249, 239, 112}},
    {"rubikvinyl", "Rubik Vinyl", 291, {236, 188, 242, 243, 263, 239, 233, 198, 229, 237, 102}},
    {"rubikiso", "Rubik Iso", 287, {253, 196, 249, 250, 259, 243, 244, 223, 254, 241, 113}},
    {"rubikglitch", "Rubik Glitch", 435, {303, 261, 304, 407, 372, 267, 282, 262, 332, 299, 130}},
    {"rubikwetpaint", "Rubik Wet Paint", 223, {191, 149, 187, 189, 195, 184, 184, 166, 189, 182, 86}},
    {"rubikdoodleshadow", "Rubik Doodle", 297, {259, 213, 256, 261, 269, 254, 256, 231, 257, 254, 121}},
    {"rubikbeastly", "Rubik Beastly", 263, {212, 192, 235, 212, 215, 198, 206, 198, 203, 203, 116}},
    {"rubikscribble", "Rubik Scribble", 287, {252, 198, 248, 249, 259, 243, 251, 220, 251, 241, 113}},
    {"rubikmarkerhatch", "Rubik Hatch", 293, {258, 201, 253, 255, 265, 249, 249, 225, 257, 246, 116}},
    {"rubikgemstones", "Rubik Gemstones", 293, {258, 201, 253, 255, 265, 248, 249, 226, 256, 246, 116}},
    {"rubikmoonrocks", "Rubik Moonrocks", 301, {266, 207, 261, 263, 273, 257, 257, 232, 263, 254, 119}},
    {"rubikspraypaint", "Rubik Spray", 280, {247, 191, 241, 243, 252, 237, 237, 214, 245, 234, 110}},
};

} // namespace sphaira::ui::menu::homebrew::clocks
