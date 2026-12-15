#pragma once

#include "Game.h"

// Owner: Member 5 (2D HUD, Scoring, Persistence & QA)
// Draws the current menu screen and finds the entry under the mouse.

void renderMenu(const GameContext& ctx, int windowWidth, int windowHeight);

// Index of the menu entry at this pixel, or -1 if there is none.
int menuItemAt(const GameContext& ctx, int windowHeight, int mouseX, int mouseY);
