#ifndef __DECK__
#define __DECK__

#include "tonc.h"

enum SUITS_ENUM{ SPADES, CLUBS, HEARTS, DIAMONDS };

struct Card{
    int value; //ace is 1, king is 13
    SUITS_ENUM suit; //s,c,h,d
};

struct Deck{
    Card data[52];
    int dataInd;
};

extern Deck currDeck;

extern const char* SUITS[4];

extern const char* VALUES[13];

void shuffle();
Card drawCard();

#endif