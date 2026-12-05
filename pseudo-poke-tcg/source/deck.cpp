#include "deck.hpp"
#include "terminal.hpp"

const char* NAMES[8] = {
    "Plantman",
    "Fireman",
    "Waterman",
    "Electricman",
    "Fire Energy",
    "Water Energy",
    "Grass Energy",
    "Electric Energy"
};

B_Card plantman = {
    1,
    70,
    0,
    {
        10,
        0,
        1,
        {TYPES_ENUM::BLANK}
    },
    TYPES_ENUM::FIRE,
    TYPES_ENUM::ELECTRIC,
    TYPES_ENUM::GRASS
};

B_Card fireman = {
    1,
    60,
    1,
    {
        20,
        0,
        2,
        {TYPES_ENUM::FIRE, TYPES_ENUM::FIRE}
    },
    TYPES_ENUM::WATER,
    TYPES_ENUM::GRASS,
    TYPES_ENUM::FIRE
};

B_Card waterman = {
    1,
    60,
    2,
    {
        20,
        0,
        2,
        {TYPES_ENUM::WATER, TYPES_ENUM::BLANK}
    },
    TYPES_ENUM::ELECTRIC,
    TYPES_ENUM::FIRE,
    TYPES_ENUM::WATER
};

B_Card electricman = {
    0,
    60,
    3,
    {
        10,
        0,
        1,
        {TYPES_ENUM::ELECTRIC}
    },
    TYPES_ENUM::GRASS,
    TYPES_ENUM::WATER,
    TYPES_ENUM::ELECTRIC
};

const char* TYPES[5] = {
    "Blank",
    "Fire",
    "Water",
    "Grass",
    "Electric"
};

// Energy cards: id, type and kind are the only meaningful fields
B_Card fireEnergy     = { 0, 0, 4, {}, TYPES_ENUM::BLANK, TYPES_ENUM::BLANK, TYPES_ENUM::FIRE,     CARD_KIND::ENERGY_CARD };
B_Card waterEnergy    = { 0, 0, 5, {}, TYPES_ENUM::BLANK, TYPES_ENUM::BLANK, TYPES_ENUM::WATER,    CARD_KIND::ENERGY_CARD };
B_Card grassEnergy    = { 0, 0, 6, {}, TYPES_ENUM::BLANK, TYPES_ENUM::BLANK, TYPES_ENUM::GRASS,    CARD_KIND::ENERGY_CARD };
B_Card electricEnergy = { 0, 0, 7, {}, TYPES_ENUM::BLANK, TYPES_ENUM::BLANK, TYPES_ENUM::ELECTRIC, CARD_KIND::ENERGY_CARD };

#define MONSTERS_PER_DECK 24 // the rest of the deck is energy

B_Deck waterDeck;
B_Deck plantDeck;

static void fillDeck(B_Deck* deck, B_Card* monster, B_Card* energy){
    for(int i = 0; i < DECK_SIZE; i++){
        deck->deck[i] = (i < MONSTERS_PER_DECK) ? monster : energy;
    }
}

static void resetPlayer(Deck* player, B_Deck* base){
    player->base_deck = base;
    player->cardsInDeckCt = 0;
    player->cardsInHandCt = 0;
    player->cardsInPlayCt = 0;
    player->prizesLeft = 0;
}

Deck playerDeck;
Deck opponentDeck;
void initializeDecks(){
    fillDeck(&plantDeck, &plantman, &grassEnergy);
    fillDeck(&waterDeck, &waterman, &waterEnergy);
    resetPlayer(&playerDeck, &plantDeck);
    resetPlayer(&opponentDeck, &waterDeck);
}

void shuffle(Deck* currDeck, bool reset){
    int limit = reset ? 0 : currDeck->cardsInDeckCt;
    for(int i = DECK_SIZE - 1; i > limit; i--){
        int randomInd = (qran() % (i - limit))+limit;
        B_Card* temp = currDeck->base_deck->deck[i];
        currDeck->base_deck->deck[i] = currDeck->base_deck->deck[randomInd];
        currDeck->base_deck->deck[randomInd] = temp;
    }
    if(reset) currDeck->cardsInDeckCt = 0;
}

B_Card* drawCard(Deck* Deck){
    // Draw a card from the deck
    if(Deck->cardsInDeckCt >= DECK_SIZE) return nullptr; // no more cards to draw
    B_Card* drawnCard = Deck->base_deck->deck[Deck->cardsInDeckCt];
    Deck->cardsInDeckCt++;
    return drawnCard;
}

void drawHand(Deck* currDeck){
    currDeck->cardsInHandCt = 0; // reset hand count before drawing new hand
    for(int i = 0; i < STARTING_HAND_SIZE; i++){
        B_Card* drawnCard = drawCard(currDeck);
        if(drawnCard) currDeck->hand[currDeck->cardsInHandCt++] = drawnCard;
        else Terminal::log("No more cards to draw!");
    }
}

// prize cards are set aside from the top of the deck
void setupPrizes(Deck* currDeck){
    currDeck->prizesLeft = 0;
    for(int i = 0; i < PRIZE_COUNT; i++){
        B_Card* prize = drawCard(currDeck);
        if(prize) currDeck->prize[currDeck->prizesLeft++] = prize;
    }
}

bool takePrize(Deck* currDeck){
    if(currDeck->prizesLeft <= 0) return false;
    currDeck->prizesLeft--;
    currDeck->hand[currDeck->cardsInHandCt++] = currDeck->prize[currDeck->prizesLeft];
    return true;
}

void removeFromHand(Deck* currDeck, int handIndex){
    for(int i = handIndex; i < currDeck->cardsInHandCt - 1; i++){
        currDeck->hand[i] = currDeck->hand[i + 1];
    }
    currDeck->cardsInHandCt--;
}

bool playMonster(Deck* currDeck, int handIndex){
    B_Card* base = currDeck->hand[handIndex];
    if(base->kind != CARD_KIND::MONSTER_CARD) return false;
    if(currDeck->cardsInPlayCt >= MAX_CARDS_IN_PLAY) return false;

    Card& card = currDeck->cardsInPlay[currDeck->cardsInPlayCt++];
    card.base_card = base;
    card.hpRemaining = base->hitpoints;
    card.energyCount = 0;
    removeFromHand(currDeck, handIndex);
    return true;
}

bool attachEnergy(Deck* currDeck, int handIndex, int inPlayIndex){
    B_Card* energy = currDeck->hand[handIndex];
    if(energy->kind != CARD_KIND::ENERGY_CARD) return false;
    if(inPlayIndex < 0 || inPlayIndex >= currDeck->cardsInPlayCt) return false;

    Card& target = currDeck->cardsInPlay[inPlayIndex];
    if(target.energyCount >= MAX_ENERGY_ATTACHED) return false;

    target.energyAttached[target.energyCount++] = energy;
    removeFromHand(currDeck, handIndex);
    return true;
}

// removes a card (and its attached energy) from play, shifting the bench down
void removeFromPlay(Deck* currDeck, int inPlayIndex){
    for(int i = inPlayIndex; i < currDeck->cardsInPlayCt - 1; i++){
        currDeck->cardsInPlay[i] = currDeck->cardsInPlay[i + 1];
    }
    currDeck->cardsInPlayCt--;
}

void swapWithActive(Deck* currDeck, int inPlayIndex){
    Card temp = currDeck->cardsInPlay[0];
    currDeck->cardsInPlay[0] = currDeck->cardsInPlay[inPlayIndex];
    currDeck->cardsInPlay[inPlayIndex] = temp;
}

int countEnergyOfType(const Card* card, TYPES_ENUM type){
    int count = 0;
    for(int i = 0; i < card->energyCount; i++){
        if(card->energyAttached[i]->type == type) count++;
    }
    return count;
}
