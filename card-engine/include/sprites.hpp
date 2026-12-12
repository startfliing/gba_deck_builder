#ifndef __SPRITES__
#define __SPRITES__

#include "tonc.h"
#include "deck.hpp"

struct card_sprite{
    OBJ_ATTR* sprite;
    OBJ_AFFINE* affine;
    int spriteInd;
    bool faceDown;
    Card card;
};

// Positions and scales use 8 fractional bits: 256 = 1.0.
struct CardVisual {
    int x;
    int y;
    int angle;  // Unwrapped: 65536 = one full revolution.
    int width;  // 256 = normal width; must be at least 3.
    int height; // 256 = normal height; must be at least 3.
    bool faceDown;
};

extern OBJ_ATTR buffer[128];
extern OBJ_AFFINE* affineBuffer;
extern int sprite_ct;

card_sprite buildCardSprite(Card card);
void updateOAM();
void updateCards();
void updateCardSprite(card_sprite* cs, CardVisual& cv);

#endif // __SPRITES__