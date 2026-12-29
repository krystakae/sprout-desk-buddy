#pragma once
#include <Arduino.h>
#include "config.h"

// Convert 24-bit RGB to 16-bit RGB565
constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

struct ThemePalette {
    // Mushroom cap colors
    uint16_t capMain;
    uint16_t capDark;
    uint16_t capHighlight;
    uint16_t capSpot;
    uint16_t capUnder;

    // Mushroom stem & face
    uint16_t stemMain;
    uint16_t stemShadow;
    uint16_t blush;
    uint16_t eyeDark;

    // Cozy environment accents
    uint16_t hillBack;
    uint16_t hillFront;
    uint16_t mossLight;
    uint16_t mossDark;
    uint16_t flowerA;
    uint16_t flowerB;

    // UI / Clock accents
    uint16_t clockBgTop;
    uint16_t clockBgBot;
    uint16_t clockAccent;
    uint16_t clockText;
    uint16_t clockSubtext;
    uint16_t heartColor;
    uint16_t scarfA;
    uint16_t scarfB;
};

inline const ThemePalette& getThemePalette(ThemeId id) {
    static const ThemePalette palettes[6] = {
        // 0: Classic Soft-Red Toadstool (Default Cottagecore)
        {
            rgb565(224, 92, 86),    // capMain (warm soft coral-red)
            rgb565(178, 60, 58),    // capDark
            rgb565(245, 134, 126),  // capHighlight
            rgb565(252, 243, 224),  // capSpot (warm cream)
            rgb565(232, 212, 184),  // capUnder
            rgb565(252, 241, 220),  // stemMain
            rgb565(224, 206, 178),  // stemShadow
            rgb565(245, 146, 152),  // blush
            rgb565(46, 34, 32),     // eyeDark
            rgb565(74, 112, 72),    // hillBack
            rgb565(94, 138, 82),    // hillFront
            rgb565(126, 172, 98),   // mossLight
            rgb565(66, 102, 58),    // mossDark
            rgb565(252, 226, 126),  // flowerA (buttercup)
            rgb565(252, 244, 232),  // flowerB (daisy)
            rgb565(30, 38, 34),     // clockBgTop
            rgb565(22, 28, 25),     // clockBgBot
            rgb565(232, 114, 102),  // clockAccent
            rgb565(252, 244, 228),  // clockText
            rgb565(178, 194, 172),  // clockSubtext
            rgb565(248, 114, 132),  // heartColor
            rgb565(116, 166, 110),  // scarfA
            rgb565(246, 228, 186)   // scarfB
        },
        // 1: Sakura Pink (Soft Strawberry Kawaii)
        {
            rgb565(242, 146, 174),  // capMain
            rgb565(204, 104, 136),  // capDark
            rgb565(252, 186, 206),  // capHighlight
            rgb565(255, 246, 248),  // capSpot
            rgb565(242, 220, 216),  // capUnder
            rgb565(255, 246, 236),  // stemMain
            rgb565(234, 216, 206),  // stemShadow
            rgb565(248, 132, 158),  // blush
            rgb565(64, 42, 50),     // eyeDark
            rgb565(92, 126, 94),    // hillBack
            rgb565(116, 154, 112),  // hillFront
            rgb565(146, 184, 132),  // mossLight
            rgb565(82, 114, 80),    // mossDark
            rgb565(255, 198, 216),  // flowerA (sakura)
            rgb565(255, 248, 242),  // flowerB
            rgb565(42, 32, 40),     // clockBgTop
            rgb565(28, 22, 28),     // clockBgBot
            rgb565(246, 158, 184),  // clockAccent
            rgb565(255, 244, 246),  // clockText
            rgb565(208, 184, 196),  // clockSubtext
            rgb565(255, 134, 168),  // heartColor
            rgb565(244, 176, 198),  // scarfA
            rgb565(255, 244, 236)   // scarfB
        },
        // 2: Sage Moss (Deep Woodland Fairy)
        {
            rgb565(126, 174, 122),  // capMain
            rgb565(88, 134, 88),    // capDark
            rgb565(166, 208, 154),  // capHighlight
            rgb565(246, 242, 218),  // capSpot
            rgb565(222, 218, 192),  // capUnder
            rgb565(248, 242, 224),  // stemMain
            rgb565(216, 210, 188),  // stemShadow
            rgb565(238, 158, 146),  // blush
            rgb565(40, 48, 38),     // eyeDark
            rgb565(64, 102, 70),    // hillBack
            rgb565(82, 126, 84),    // hillFront
            rgb565(132, 182, 114),  // mossLight
            rgb565(56, 92, 58),     // mossDark
            rgb565(248, 236, 158),  // flowerA
            rgb565(214, 240, 212),  // flowerB
            rgb565(24, 36, 30),     // clockBgTop
            rgb565(18, 26, 22),     // clockBgBot
            rgb565(148, 198, 138),  // clockAccent
            rgb565(244, 246, 234),  // clockText
            rgb565(166, 194, 168),  // clockSubtext
            rgb565(244, 142, 138),  // heartColor
            rgb565(212, 154, 104),  // scarfA
            rgb565(248, 240, 216)   // scarfB
        },
        // 3: Autumn Amber (Pumpkin & Maple Cozy)
        {
            rgb565(228, 138, 66),   // capMain
            rgb565(184, 96, 40),    // capDark
            rgb565(248, 178, 104),  // capHighlight
            rgb565(254, 242, 214),  // capSpot
            rgb565(234, 206, 170),  // capUnder
            rgb565(252, 238, 214),  // stemMain
            rgb565(224, 200, 168),  // stemShadow
            rgb565(238, 134, 112),  // blush
            rgb565(54, 34, 24),     // eyeDark
            rgb565(112, 98, 60),    // hillBack
            rgb565(138, 118, 68),   // hillFront
            rgb565(168, 142, 74),   // mossLight
            rgb565(96, 82, 48),     // mossDark
            rgb565(246, 162, 76),   // flowerA
            rgb565(244, 214, 128),  // flowerB
            rgb565(40, 30, 24),     // clockBgTop
            rgb565(28, 20, 16),     // clockBgBot
            rgb565(240, 156, 82),   // clockAccent
            rgb565(254, 244, 224),  // clockText
            rgb565(204, 184, 158),  // clockSubtext
            rgb565(244, 124, 96),   // heartColor
            rgb565(184, 74, 62),    // scarfA
            rgb565(248, 218, 148)   // scarfB
        },
        // 4: Lavender Mist (Dreamy Twilight Fairy)
        {
            rgb565(172, 138, 222),  // capMain
            rgb565(132, 98, 186),   // capDark
            rgb565(208, 182, 246),  // capHighlight
            rgb565(250, 244, 255),  // capSpot
            rgb565(228, 218, 238),  // capUnder
            rgb565(252, 246, 240),  // stemMain
            rgb565(222, 214, 220),  // stemShadow
            rgb565(242, 152, 188),  // blush
            rgb565(48, 38, 64),     // eyeDark
            rgb565(80, 108, 94),    // hillBack
            rgb565(98, 132, 112),   // hillFront
            rgb565(136, 174, 146),  // mossLight
            rgb565(68, 96, 84),     // mossDark
            rgb565(218, 192, 252),  // flowerA
            rgb565(252, 242, 186),  // flowerB
            rgb565(32, 28, 46),     // clockBgTop
            rgb565(22, 18, 34),     // clockBgBot
            rgb565(188, 156, 238),  // clockAccent
            rgb565(248, 244, 255),  // clockText
            rgb565(188, 180, 212),  // clockSubtext
            rgb565(244, 144, 194),  // heartColor
            rgb565(146, 118, 204),  // scarfA
            rgb565(244, 236, 255)   // scarfB
        },
        // 5: Blueberry Mist (Soft Periwinkle-Cornflower Cottagecore Blue)
        {
            rgb565(112, 156, 226),  // capMain
            rgb565(74, 114, 184),   // capDark
            rgb565(156, 194, 248),  // capHighlight
            rgb565(248, 250, 255),  // capSpot
            rgb565(216, 224, 240),  // capUnder
            rgb565(250, 248, 242),  // stemMain
            rgb565(216, 220, 232),  // stemShadow
            rgb565(244, 152, 178),  // blush
            rgb565(36, 44, 66),     // eyeDark
            rgb565(72, 108, 104),   // hillBack
            rgb565(90, 134, 120),   // hillFront
            rgb565(126, 178, 154),  // mossLight
            rgb565(58, 92, 88),     // mossDark
            rgb565(156, 198, 252),  // flowerA (bluebell)
            rgb565(248, 248, 255),  // flowerB (white blossom)
            rgb565(24, 32, 48),     // clockBgTop
            rgb565(16, 22, 34),     // clockBgBot
            rgb565(132, 178, 244),  // clockAccent
            rgb565(244, 248, 255),  // clockText
            rgb565(176, 196, 224),  // clockSubtext
            rgb565(248, 132, 168),  // heartColor
            rgb565(98, 146, 214),   // scarfA
            rgb565(242, 246, 255)   // scarfB
        }
    };
    uint8_t idx = static_cast<uint8_t>(id);
    if (idx >= 6) idx = 0;
    return palettes[idx];
}

struct CharacterCoat {
    uint16_t furMain;
    uint16_t furShadow;
    uint16_t belly;
    uint16_t accentDark;
    uint16_t earInner;
};

// Subtle themed coat variants for Woodland Bunny (keeps cozy natural fur feel)
inline const CharacterCoat& getBunnyCoat(ThemeId id) {
    static const CharacterCoat coats[6] = {
        // 0: Classic warm cream bunny
        { rgb565(248, 240, 224), rgb565(218, 204, 184), rgb565(255, 250, 242), rgb565(132, 108, 92),  rgb565(244, 174, 182) },
        // 1: Sakura strawberry-cream bunny
        { rgb565(252, 236, 238), rgb565(228, 200, 208), rgb565(255, 248, 250), rgb565(146, 104, 118), rgb565(248, 162, 188) },
        // 2: Sage warm oatmeal bunny
        { rgb565(238, 232, 214), rgb565(204, 198, 174), rgb565(250, 246, 234), rgb565(112, 114, 94),  rgb565(236, 178, 170) },
        // 3: Autumn toasted cinnamon bunny
        { rgb565(224, 188, 154), rgb565(186, 146, 112), rgb565(248, 234, 214), rgb565(116, 76, 52),   rgb565(238, 164, 152) },
        // 4: Lavender moonlight-cream bunny
        { rgb565(242, 236, 248), rgb565(208, 198, 224), rgb565(252, 248, 255), rgb565(118, 102, 144), rgb565(234, 168, 210) },
        // 5: Blueberry frosty cream-blue bunny
        { rgb565(240, 244, 252), rgb565(198, 210, 232), rgb565(252, 254, 255), rgb565(96, 112, 146),  rgb565(236, 168, 196) }
    };
    uint8_t idx = static_cast<uint8_t>(id);
    if (idx >= 6) idx = 0;
    return coats[idx];
}

// Subtle themed coat variants for Woodland Raccoon (classic bandit mask + striped tail)
inline const CharacterCoat& getRaccoonCoat(ThemeId id) {
    static const CharacterCoat coats[6] = {
        // 0: Classic silver-gray raccoon
        { rgb565(166, 168, 176), rgb565(126, 128, 138), rgb565(234, 230, 222), rgb565(64, 62, 70),    rgb565(216, 176, 174) },
        // 1: Sakura rosy dusty-gray raccoon
        { rgb565(182, 166, 176), rgb565(142, 124, 138), rgb565(244, 234, 236), rgb565(82, 62, 76),    rgb565(238, 174, 190) },
        // 2: Sage mossy woodland-gray raccoon
        { rgb565(156, 166, 156), rgb565(118, 128, 118), rgb565(232, 234, 220), rgb565(56, 66, 58),    rgb565(214, 182, 170) },
        // 3: Autumn warm cocoa raccoon
        { rgb565(168, 138, 116), rgb565(132, 104, 84),  rgb565(240, 224, 202), rgb565(74, 52, 40),    rgb565(222, 166, 148) },
        // 4: Lavender twilight slate-violet raccoon
        { rgb565(160, 156, 184), rgb565(122, 116, 148), rgb565(236, 232, 246), rgb565(62, 54, 84),    rgb565(224, 170, 206) },
        // 5: Blueberry misty slate-blue raccoon
        { rgb565(152, 168, 194), rgb565(112, 128, 158), rgb565(234, 240, 248), rgb565(48, 58, 84),    rgb565(224, 174, 196) }
    };
    uint8_t idx = static_cast<uint8_t>(id);
    if (idx >= 6) idx = 0;
    return coats[idx];
}

// Subtle themed coat variants for German Shepherd (classic black-and-tan shifting softly per theme)
inline const CharacterCoat& getShepherdCoat(ThemeId id) {
    static const CharacterCoat coats[6] = {
        // 0: Classic black-and-tan shepherd
        { rgb565(218, 168, 104), rgb565(176, 128, 72),  rgb565(248, 224, 184), rgb565(54, 42, 36),    rgb565(226, 166, 154) },
        // 1: Sakura cream-and-rose shepherd
        { rgb565(234, 186, 162), rgb565(196, 144, 124), rgb565(254, 236, 224), rgb565(72, 48, 56),    rgb565(246, 164, 186) },
        // 2: Sage woodland sable shepherd
        { rgb565(196, 168, 118), rgb565(156, 132, 86),  rgb565(242, 232, 198), rgb565(52, 54, 42),    rgb565(222, 174, 158) },
        // 3: Autumn cinnamon-red sable shepherd
        { rgb565(216, 138, 76),  rgb565(172, 98, 48),   rgb565(248, 218, 178), rgb565(58, 36, 28),    rgb565(232, 154, 134) },
        // 4: Lavender moonlight silver shepherd
        { rgb565(196, 184, 212), rgb565(156, 142, 176), rgb565(244, 238, 252), rgb565(52, 44, 72),    rgb565(228, 168, 206) },
        // 5: Blueberry frosted-blue sable shepherd
        { rgb565(188, 202, 224), rgb565(144, 162, 192), rgb565(242, 246, 255), rgb565(42, 52, 74),    rgb565(228, 168, 186) }
    };
    uint8_t idx = static_cast<uint8_t>(id);
    if (idx >= 6) idx = 0;
    return coats[idx];
}

// Linear interpolation between two RGB565 colors (t in 0..255)
inline uint16_t lerp565(uint16_t c1, uint16_t c2, uint8_t t) {
    uint16_t r1 = (c1 >> 11) & 0x1F, g1 = (c1 >> 5) & 0x3F, b1 = c1 & 0x1F;
    uint16_t r2 = (c2 >> 11) & 0x1F, g2 = (c2 >> 5) & 0x3F, b2 = c2 & 0x1F;
    uint16_t r = r1 + (((int)r2 - (int)r1) * t) / 255;
    uint16_t g = g1 + (((int)g2 - (int)g1) * t) / 255;
    uint16_t b = b1 + (((int)b2 - (int)b1) * t) / 255;
    return (r << 11) | (g << 5) | b;
}
