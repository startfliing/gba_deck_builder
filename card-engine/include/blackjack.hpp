#ifndef __BLACKJACK__
#define __BLACKJACK__

#include "deck.hpp"
#include "timeline.hpp"
#include "sprites.hpp"

struct Hand{
    Card cards[12]; //maximum of 11 cards in a hand (in case of all aces)
    int cardCount;
};

extern Hand playerHand;
extern Hand dealerHand;

int handValue(const Hand& hand);
Card hit(Hand* hand);
void deal();

int play();


#endif