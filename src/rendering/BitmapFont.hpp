#pragma once

#include <vector>

// Tiny 5x7 uppercase bitmap font, render-agnostic: it lays a string out into a
// set of "on" pixels (col,row) that a backend converts into quads/rects. Keeping
// the font here (no SDL/GL types) makes the layout logic unit-testable.
namespace BitmapFont {

struct Pixel {
    int col;  // 0 = left of the whole string, advancing by kAdvance per glyph.
    int row;  // 0 = top, kGlyphH-1 = bottom.
};

constexpr int kGlyphW = 5;
constexpr int kGlyphH = 7;
constexpr int kAdvance = 6;  // glyph width + 1 spacing column.

// True if a glyph is defined for c (after upper-casing letters). Space is defined (blank).
bool HasGlyph(char c);

// Width of a laid-out string in font pixels (kAdvance per char).
int StringWidth(const char* text);

// Append the set pixels for every glyph in `text`. Unknown chars render blank.
void Layout(std::vector<Pixel>& out, const char* text);

}  // namespace BitmapFont
