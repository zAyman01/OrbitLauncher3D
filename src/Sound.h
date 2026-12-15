#pragma once

#include "Game.h"

// Owner: Member 5 (2D HUD, Scoring, Persistence & QA)
// Sound effects calculated at startup, so the game needs no audio files. Only one plays at a time.

void createSounds();
void playSound(GameSound sound);
void toggleMute();
