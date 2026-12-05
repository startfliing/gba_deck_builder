#ifndef __DECK__
#define __DECK__

#include "tonc.h"

enum TYPES_ENUM{ BLANK, FIRE, WATER, GRASS, ELECTRIC };
enum CARD_KIND{ MONSTER_CARD, ENERGY_CARD };

// indexed by B_Card::id
extern const char* NAMES[8];

#define MAX_ENERGY_REQ 4
#define MAX_ENERGY_ATTACHED 10
#define MAX_MOVES 2
#define DECK_SIZE 60
#define STARTING_HAND_SIZE 7
#define MAX_CARDS_IN_PLAY 6 // active (index 0) + up to 5 on the bench
#define PRIZE_COUNT 1       // raise to 6 for the full game

struct Move {
    int damage;
    int effect; // effect of the move
    int energyReqCount; // number of energy requirements for the move
    TYPES_ENUM energyReq[MAX_ENERGY_REQ]; // FIRE, WATER, GRASS, ELECTRIC
};

/**
 * Base Card
 * We can define a const base card for each monster
 */
struct B_Card {
    int retreatCost; // retreat cost of the card
    int hitpoints; // hitpoints of the card
    int id;
    Move moves[MAX_MOVES];
    TYPES_ENUM weakness;
    TYPES_ENUM resistance; // resistance of the card
    TYPES_ENUM type; // for energy cards, the type of energy provided
    CARD_KIND kind;  // defaults to MONSTER_CARD when omitted from an initializer
};

/**
 * Card (in play)
 * Represents a card that is currently in play, with its remaining hitpoints and attached energy.
 * It keeps track of the card's current state in the game.
 */
struct Card {
    int hpRemaining;
    int energyCount; // number of energy attached to the card
    B_Card* energyAttached[MAX_ENERGY_ATTACHED]; // energy attached to the card
    B_Card* base_card;
};

struct B_Deck {
    B_Card* deck[DECK_SIZE];
};

struct Deck {
    B_Deck* base_deck; // pointer to the base deck
    int cardsInDeckCt; // index of the next card to draw from the deck
    B_Card* hand[DECK_SIZE];
    int cardsInHandCt;
    Card cardsInPlay[MAX_CARDS_IN_PLAY]; // [0] is the active card, the rest is the bench
    int cardsInPlayCt;
    B_Card* prize[PRIZE_COUNT];
    int prizesLeft; // number of prize cards still to be taken; the owner wins at 0
};

extern Deck playerDeck;
extern Deck opponentDeck;

extern const char* TYPES[5];

void initializeDecks();
void shuffle(Deck* currDeck, bool reset);
B_Card* drawCard(Deck* Deck);
void drawHand(Deck* currDeck);
void setupPrizes(Deck* currDeck);
bool takePrize(Deck* currDeck); // moves one prize card into the hand

void removeFromHand(Deck* currDeck, int handIndex);
bool playMonster(Deck* currDeck, int handIndex); // hand -> active slot, or bench if one is already active
bool attachEnergy(Deck* currDeck, int handIndex, int inPlayIndex);
void removeFromPlay(Deck* currDeck, int inPlayIndex);
void swapWithActive(Deck* currDeck, int inPlayIndex);
int countEnergyOfType(const Card* card, TYPES_ENUM type);

#endif