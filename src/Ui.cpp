#include "Ui.h"
#include "Math3D.h"
#include <windows.h>
#include <GL/freeglut.h>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <map>
#include <vector>

// Owner: Member 5 (2D HUD, Scoring, Persistence & QA)

namespace {
// Bahnschrift is Windows' version of DIN, the lettering of engineering drawings and road signs.
constexpr const char* FONT_NAME = "Bahnschrift";
constexpr int FIRST_LETTER = 32;
constexpr int LETTER_COUNT = 95; // All printable ASCII characters.
constexpr int ATLAS_COLUMNS = 16;

// One texture holding every letter of the font at one size, plus each letter's width.
struct Font {
    GLuint texture = 0;
    int cellSize = 0;
    int atlasSize = 0;
    std::array<int, LETTER_COUNT> widths{};
};

// Lets Windows draw all letters into a bitmap once. GLUT's own fonts are either slow (bitmap) or
// thin outlines (stroke); textured rectangles are fast and look like real text.
Font createFont(int size) {
    Font font;
    font.cellSize = size + 4; // A gap, so neighboring letters never bleed into each other.
    font.atlasSize = 64;
    while (font.atlasSize < font.cellSize * ATLAS_COLUMNS) {
        font.atlasSize *= 2; // OpenGL 1.1 needs power-of-two textures.
    }

    BITMAPINFO format{};
    format.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    format.bmiHeader.biWidth = font.atlasSize;
    format.bmiHeader.biHeight = -font.atlasSize; // Negative: first row at the top.
    format.bmiHeader.biPlanes = 1;
    format.bmiHeader.biBitCount = 32;

    HDC canvas = CreateCompatibleDC(nullptr);
    void* bits = nullptr;
    HBITMAP bitmap = CreateDIBSection(canvas, &format, DIB_RGB_COLORS, &bits, nullptr, 0);
    HFONT windowsFont = CreateFontA(size, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, ANSI_CHARSET,
                                    OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                                    DEFAULT_PITCH, FONT_NAME);
    HGDIOBJ oldBitmap = SelectObject(canvas, bitmap);
    HGDIOBJ oldFont = SelectObject(canvas, windowsFont);
    SetTextColor(canvas, RGB(255, 255, 255));
    SetBkMode(canvas, TRANSPARENT);

    for (int i = 0; i < LETTER_COUNT; ++i) {
        const char letter = static_cast<char>(FIRST_LETTER + i);
        SIZE extent{};
        GetTextExtentPoint32A(canvas, &letter, 1, &extent);
        font.widths[static_cast<std::size_t>(i)] = extent.cx;
        TextOutA(canvas, (i % ATLAS_COLUMNS) * font.cellSize, (i / ATLAS_COLUMNS) * font.cellSize, &letter, 1);
    }
    GdiFlush();

    // White text on black: any color channel is the letter's opacity.
    const auto* colors = static_cast<const unsigned char*>(bits);
    std::vector<unsigned char> opacity(static_cast<std::size_t>(font.atlasSize * font.atlasSize));
    for (std::size_t i = 0; i < opacity.size(); ++i) {
        opacity[i] = colors[i * 4];
    }
    SelectObject(canvas, oldFont);
    SelectObject(canvas, oldBitmap);
    DeleteObject(windowsFont);
    DeleteObject(bitmap);
    DeleteDC(canvas);

    glGenTextures(1, &font.texture);
    glBindTexture(GL_TEXTURE_2D, font.texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, font.atlasSize, font.atlasSize, 0, GL_ALPHA,
                 GL_UNSIGNED_BYTE, opacity.data());
    return font;
}

// Every size gets its own texture, so letters map pixel for pixel and stay sharp.
const Font& fontOfSize(int size) {
    static std::map<int, Font> fonts;
    const auto found = fonts.find(size);
    return (found != fonts.end()) ? found->second : fonts.emplace(size, createFont(size)).first->second;
}

float textWidth(const Font& font, const std::string& text) {
    int width = 0;
    for (const char letter : text) {
        width += font.widths[static_cast<std::size_t>(letter - FIRST_LETTER)];
    }
    return static_cast<float>(width);
}

void drawStar(float centerX, float centerY, float radius, bool isFilled) {
    glBegin(isFilled ? GL_TRIANGLE_FAN : GL_LINE_LOOP);
    if (isFilled) {
        glVertex2f(centerX, centerY);
    }
    for (int i = 0; i <= 10; ++i) {
        const float angle = static_cast<float>(i) * PI_F / 5.0f;
        const float r = (i % 2 == 0) ? radius : radius * 0.42f;
        glVertex2f(centerX + r * std::sin(angle), centerY - r * std::cos(angle));
    }
    glEnd();
}
} // namespace

void beginUi(float windowWidth, float windowHeight) {
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0.0, windowWidth, windowHeight, 0.0);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT | GL_COLOR_BUFFER_BIT | GL_TEXTURE_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glLineWidth(1.3f);
}

void endUi() {
    glPopAttrib();
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

void drawText(float x, float y, const std::string& text, int size, const Color& color, Align align) {
    const Font& font = fontOfSize(size);
    if (align == Align::CENTER) {
        x -= textWidth(font, text) * 0.5f;
    } else if (align == Align::RIGHT) {
        x -= textWidth(font, text);
    }
    // Whole pixels only: a letter between two pixels would be blurred.
    x = std::round(x);
    y = std::round(y);

    const float texel = 1.0f / static_cast<float>(font.atlasSize);
    const float height = static_cast<float>(size);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, font.texture);
    glColor4f(color.r, color.g, color.b, color.a);
    glBegin(GL_QUADS);
    for (const char letter : text) {
        const int index = letter - FIRST_LETTER;
        const float width = static_cast<float>(font.widths[static_cast<std::size_t>(index)]);
        const float u = static_cast<float>((index % ATLAS_COLUMNS) * font.cellSize) * texel;
        const float v = static_cast<float>((index / ATLAS_COLUMNS) * font.cellSize) * texel;
        glTexCoord2f(u, v);
        glVertex2f(x, y);
        glTexCoord2f(u + width * texel, v);
        glVertex2f(x + width, y);
        glTexCoord2f(u + width * texel, v + height * texel);
        glVertex2f(x + width, y + height);
        glTexCoord2f(u, v + height * texel);
        glVertex2f(x, y + height);
        x += width;
    }
    glEnd();
    glDisable(GL_TEXTURE_2D);
}

void drawRect(const Rect& rect, const Color& left, const Color& right) {
    glBegin(GL_QUADS);
    glColor4f(left.r, left.g, left.b, left.a);
    glVertex2f(rect.x, rect.y + rect.h);
    glVertex2f(rect.x, rect.y);
    glColor4f(right.r, right.g, right.b, right.a);
    glVertex2f(rect.x + rect.w, rect.y);
    glVertex2f(rect.x + rect.w, rect.y + rect.h);
    glEnd();
}

void drawStars(float x, float centerY, float radius, int earned) {
    for (int i = 0; i < 3; ++i) {
        const bool isEarned = i < earned;
        const Color color = isEarned ? SUN_GOLD : Color{0.45f, 0.52f, 0.62f};
        glColor3f(color.r, color.g, color.b);
        drawStar(x + radius + static_cast<float>(i) * radius * 2.4f, centerY, radius, isEarned);
    }
}

std::string formatPoints(int points) {
    std::string digits = std::to_string(std::abs(points));
    for (int i = static_cast<int>(digits.size()) - 3; i > 0; i -= 3) {
        digits.insert(static_cast<std::size_t>(i), ",");
    }
    return (points < 0) ? "-" + digits : digits;
}
