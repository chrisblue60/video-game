#include "playtest/RenderStyleLibrary.hpp"

#include <algorithm>

#include "content/AssetManifest.hpp"

RenderPalette RenderStyleLibrary::DayPalette() { return RenderPalette{}; }

RenderPalette RenderStyleLibrary::NightPalette() {
    RenderPalette p{};
    p.skyR = 15;
    p.skyG = 18;
    p.skyB = 30;
    p.groundR = 26;
    p.groundG = 55;
    p.groundB = 28;
    return p;
}

CharacterRenderProfile RenderStyleLibrary::DefaultTargetProfile() {
    const AssetBounds bounds = AssetManifest::BoundsOrDefault("enemy_basic");
    CharacterRenderProfile p{};
    p.bodyHeightMeters = bounds.height;
    p.bodyHalfWidthMeters = bounds.halfWidth;
    p.shoulderWidthMeters = std::max(0.48F, bounds.halfWidth * 1.7F);
    p.legLengthMeters = std::max(0.6F, bounds.height * 0.52F);
    return p;
}

PropRenderProfile RenderStyleLibrary::LibraryTerminalProfile() {
    PropRenderProfile p{};
    p.primaryR = 52;
    p.primaryG = 72;
    p.primaryB = 88;
    p.accentR = 100;
    p.accentG = 190;
    p.accentB = 255;
    p.heightMeters = 1.9F;
    p.halfWidthMeters = 0.55F;
    return p;
}

PropRenderProfile RenderStyleLibrary::BuildParcelProfile() {
    PropRenderProfile p{};
    p.primaryR = 150;
    p.primaryG = 118;
    p.primaryB = 72;
    p.accentR = 255;
    p.accentG = 185;
    p.accentB = 80;
    p.heightMeters = 0.35F;
    p.halfWidthMeters = 1.15F;
    return p;
}

PropRenderProfile RenderStyleLibrary::PlayerOwnedParcelProfile() {
    PropRenderProfile p{};
    p.primaryR = 62;
    p.primaryG = 132;
    p.primaryB = 105;
    p.accentR = 95;
    p.accentG = 245;
    p.accentB = 170;
    p.heightMeters = 0.45F;
    p.halfWidthMeters = 1.25F;
    return p;
}

PropRenderProfile RenderStyleLibrary::PlayerStructureProfile() {
    PropRenderProfile p{};
    p.primaryR = 78;
    p.primaryG = 96;
    p.primaryB = 118;
    p.accentR = 95;
    p.accentG = 245;
    p.accentB = 170;
    p.heightMeters = 2.4F;
    p.halfWidthMeters = 1.0F;
    return p;
}

PropRenderProfile RenderStyleLibrary::CoverObjectProfile() {
    PropRenderProfile p{};
    p.primaryR = 132;
    p.primaryG = 142;
    p.primaryB = 136;
    p.accentR = 92;
    p.accentG = 100;
    p.accentB = 98;
    p.heightMeters = 1.6F;
    p.halfWidthMeters = 0.8F;
    return p;
}

PropRenderProfile RenderStyleLibrary::DiningTableProfile() {
    PropRenderProfile p{};
    p.primaryR = 92;
    p.primaryG = 62;
    p.primaryB = 38;
    p.accentR = 150;
    p.accentG = 104;
    p.accentB = 62;
    p.heightMeters = 0.74F;
    p.halfWidthMeters = 1.6F;
    return p;
}

PropRenderProfile RenderStyleLibrary::PortableObjectProfile(MaterialType material) {
    PropRenderProfile p{};
    p.heightMeters = 0.45F;
    p.halfWidthMeters = 0.28F;
    switch (material) {
        case MaterialType::Glass:
            p.primaryR = 132;
            p.primaryG = 218;
            p.primaryB = 235;
            p.accentR = 236;
            p.accentG = 252;
            p.accentB = 255;
            break;
        case MaterialType::Wood:
            p.primaryR = 156;
            p.primaryG = 94;
            p.primaryB = 48;
            p.accentR = 232;
            p.accentG = 178;
            p.accentB = 98;
            break;
        case MaterialType::Metal:
            p.primaryR = 154;
            p.primaryG = 164;
            p.primaryB = 172;
            p.accentR = 238;
            p.accentG = 242;
            p.accentB = 246;
            break;
        case MaterialType::Water:
            p.primaryR = 50;
            p.primaryG = 126;
            p.primaryB = 205;
            p.accentR = 148;
            p.accentG = 218;
            p.accentB = 255;
            break;
        case MaterialType::EnergyField:
            p.primaryR = 144;
            p.primaryG = 86;
            p.primaryB = 238;
            p.accentR = 100;
            p.accentG = 245;
            p.accentB = 220;
            break;
        case MaterialType::DefaultSolid:
        default:
            p.primaryR = 198;
            p.primaryG = 198;
            p.primaryB = 186;
            p.accentR = 115;
            p.accentG = 125;
            p.accentB = 135;
            break;
    }
    return p;
}

EnvironmentRenderProfile RenderStyleLibrary::EnvironmentProfile() { return EnvironmentRenderProfile{}; }
