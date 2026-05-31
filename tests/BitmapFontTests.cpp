#include "rendering/BitmapFont.hpp"

#include <iostream>
#include <vector>

namespace {
int Fail(const char* message) {
    std::cerr << "[FAIL] " << message << "\n";
    return 1;
}
}  // namespace

int main() {
    // Coverage: letters, digits, space, and the symbols the UI uses all have glyphs.
    const char* required = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-:./!";
    for (const char* p = required; *p != '\0'; ++p) {
        if (!BitmapFont::HasGlyph(*p)) return Fail("missing required glyph");
    }
    if (!BitmapFont::HasGlyph('a')) return Fail("lowercase should map to uppercase glyph");
    if (BitmapFont::HasGlyph('#')) return Fail("undefined glyph should report false");

    // A renders some pixels, all within a single glyph cell.
    std::vector<BitmapFont::Pixel> a;
    BitmapFont::Layout(a, "A");
    if (a.empty()) return Fail("A produced no pixels");
    for (const auto& px : a) {
        if (px.row < 0 || px.row >= BitmapFont::kGlyphH) return Fail("row out of range");
        if (px.col < 0 || px.col >= BitmapFont::kGlyphW) return Fail("col out of range for one glyph");
    }

    // Space is blank.
    std::vector<BitmapFont::Pixel> blank;
    BitmapFont::Layout(blank, " ");
    if (!blank.empty()) return Fail("space should be blank");

    // The second glyph advances into the next cell.
    std::vector<BitmapFont::Pixel> two;
    BitmapFont::Layout(two, "II");
    bool secondCell = false;
    for (const auto& px : two) {
        if (px.col >= BitmapFont::kAdvance) secondCell = true;
    }
    if (!secondCell) return Fail("second glyph not advanced into its cell");

    if (BitmapFont::StringWidth("ABC") != 3 * BitmapFont::kAdvance) return Fail("string width");

    std::cout << "[PASS] BitmapFont tests\n";
    return 0;
}
