#ifndef __BLACKJACK__
#define __BLACKJACK__

#include "deck.hpp"
#include "timeline.hpp"

struct card_sprite{
    OBJ_ATTR* sprite;
    OBJ_AFFINE* affine;
    int spriteInd;
    bool faceDown;
    Card card;
};

struct AnimatedCard {
    card_sprite sprite;
    CardVisual visual;
    Timeline timeline;
    bool animating = false;
};

struct Hand{
    Card cards[11]; //maximum of 11 cards in a hand (in case of all aces)
    int cardCount;
};

extern Hand playerHand;
extern Hand dealerHand;

int handValue(const Hand& hand);
AnimatedCard hit(Hand* hand);
void deal();

int play();


#endif