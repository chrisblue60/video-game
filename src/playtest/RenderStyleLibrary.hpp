#pragma once

#include "playtest/WorldProperties.hpp"

// RenderStyleLibrary centralizes visual style parameters so the renderer can
// evolve toward production-quality art direction without scattering constants.
struct RenderPalette {
    unsigned char skyR = 80;
    unsigned char skyG = 130;
    unsigned char skyB = 190;
    unsigned char groundR = 35;
    unsigned char groundG = 120;
    unsigned char groundB = 35;
};

struct CharacterRenderProfile {
    float bodyHeightMeters = 1.8F;
    float bodyHalfWidthMeters = 0.45F;
    float shoulderWidthMeters = 0.55F;
    float legLengthMeters = 0.95F;
};

struct PropRenderProfile {
    unsigned char primaryR = 190;
    unsigned char primaryG = 190;
    unsigned char primaryB = 185;
    unsigned char accentR = 90;
    unsigned char accentG = 120;
    unsigned char accentB = 150;
    float heightMeters = 1.6F;
    float halfWidthMeters = 0.6F;
};

struct EnvironmentRenderProfile {
    unsigned char buildingR = 125;
    unsigned char buildingG = 135;
    unsigned char buildingB = 132;
    unsigned char roofR = 75;
    unsigned char roofG = 82;
    unsigned char roofB = 88;
    unsigned char grassR = 56;
    unsigned char grassG = 155;
    unsigned char grassB = 72;
    unsigned char flowerR = 230;
    unsigned char flowerG = 190;
    unsigned char flowerB = 80;
};

class RenderStyleLibrary {
public:
    static RenderPalette DayPalette();
    static RenderPalette NightPalette();
    static CharacterRenderProfile DefaultTargetProfile();
    static PropRenderProfile LibraryTerminalProfile();
    static PropRenderProfile BuildParcelProfile();
    static PropRenderProfile PlayerOwnedParcelProfile();
    static PropRenderProfile PlayerStructureProfile();
    static PropRenderProfile CoverObjectProfile();
    static PropRenderProfile DiningTableProfile();
    static PropRenderProfile PortableObjectProfile(MaterialType material);
    static EnvironmentRenderProfile EnvironmentProfile();
};
