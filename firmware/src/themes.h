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
    static const ThemePalette palettes[5] = {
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
        }
    };
    uint8_t idx = static_cast<uint8_t>(id);
    if (idx >= 5) idx = 0;
    return palettes[idx];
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
