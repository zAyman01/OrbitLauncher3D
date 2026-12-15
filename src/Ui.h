#pragma once

#include <string>

// Owner: Member 5 (2D HUD, Scoring, Persistence & QA)
// 2D drawing in pixels, with (0, 0) at the top-left like mouse coordinates.

struct Color {
    float r;
    float g;
    float b;
    float a = 1.0f;
};

constexpr Color ICE_WHITE{0.92f, 0.95f, 0.98f};
constexpr Color MUTED{0.60f, 0.68f, 0.77f};
constexpr Color SUN_GOLD{0.98f, 0.75f, 0.33f};
constexpr Color GO_GREEN{0.38f, 0.88f, 0.52f};
constexpr Color ALERT_RED{0.98f, 0.40f, 0.34f};

// Text sizes are line heights in pixels.
constexpr int SMALL_TEXT = 18;
constexpr int BODY_TEXT = 24;
constexpr int HEADING_TEXT = 46;
constexpr int TITLE_TEXT = 84;

struct Rect {
    float x;
    float y;
    float w;
    float h;
};

enum class Align {
    LEFT,
    CENTER,
    RIGHT
};

// Switches from the 3D scene to 2D drawing and back. Always pair the two calls.
void beginUi(float windowWidth, float windowHeight);
void endUi();

// `y` is the top of the text line; `x` is its left edge, center, or right edge.
void drawText(float x, float y, const std::string& text, int size, const Color& color,
              Align align = Align::LEFT);

// Rectangle fading from `left` to `right`. Pass the same color twice for a plain one.
void drawRect(const Rect& rect, const Color& left, const Color& right);

// A row of three stars, `earned` of them filled.
void drawStars(float x, float centerY, float radius, int earned);

// 12345 as "12,345".
std::string formatPoints(int points);
