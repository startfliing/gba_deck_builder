#include "deck.hpp"
#include "terminal.hpp"

Deck currDeck = {
    {
        {1,SUITS_ENUM::SPADES},  {1,SUITS_ENUM::CLUBS},  {1,SUITS_ENUM::HEARTS},  {1,SUITS_ENUM::DIAMONDS},
        {2,SUITS_ENUM::SPADES},  {2,SUITS_ENUM::CLUBS},  {2,SUITS_ENUM::HEARTS},  {2,SUITS_ENUM::DIAMONDS},
        {3,SUITS_ENUM::SPADES},  {3,SUITS_ENUM::CLUBS},  {3,SUITS_ENUM::HEARTS},  {3,SUITS_ENUM::DIAMONDS},
        {4,SUITS_ENUM::SPADES},  {4,SUITS_ENUM::CLUBS},  {4,SUITS_ENUM::HEARTS},  {4,SUITS_ENUM::DIAMONDS},
        {5,SUITS_ENUM::SPADES},  {5,SUITS_ENUM::CLUBS},  {5,SUITS_ENUM::HEARTS},  {5,SUITS_ENUM::DIAMONDS},
        {6,SUITS_ENUM::SPADES},  {6,SUITS_ENUM::CLUBS},  {6,SUITS_ENUM::HEARTS},  {6,SUITS_ENUM::DIAMONDS},
        {7,SUITS_ENUM::SPADES},  {7,SUITS_ENUM::CLUBS},  {7,SUITS_ENUM::HEARTS},  {7,SUITS_ENUM::DIAMONDS},
        {8,SUITS_ENUM::SPADES},  {8,SUITS_ENUM::CLUBS},  {8,SUITS_ENUM::HEARTS},  {8,SUITS_ENUM::DIAMONDS},
        {9,SUITS_ENUM::SPADES},  {9,SUITS_ENUM::CLUBS},  {9,SUITS_ENUM::HEARTS},  {9,SUITS_ENUM::DIAMONDS},
        {10,SUITS_ENUM::SPADES}, {10,SUITS_ENUM::CLUBS}, {10,SUITS_ENUM::HEARTS}, {10,SUITS_ENUM::DIAMONDS},
        {11,SUITS_ENUM::SPADES}, {11,SUITS_ENUM::CLUBS}, {11,SUITS_ENUM::HEARTS}, {11,SUITS_ENUM::DIAMONDS},
        {12,SUITS_ENUM::SPADES}, {12,SUITS_ENUM::CLUBS}, {12,SUITS_ENUM::HEARTS}, {12,SUITS_ENUM::DIAMONDS},
        {13,SUITS_ENUM::SPADES}, {13,SUITS_ENUM::CLUBS}, {13,SUITS_ENUM::HEARTS}, {13,SUITS_ENUM::DIAMONDS}
    },
    0
};

const char* SUITS[4] = {
    "Spades",
    "Clubs",
    "Hearts",
    "Diamonds"
};

const char* VALUES[13] = {
    "Ace",
    "2",
    "3",
    "4",
    "5",
    "6",
    "7",
    "8",
    "9",
    "10",
    "Jack",
    "Queen",
    "King"
};

void shuffle(){
    for(int i = 51; i > 0; i--){
        int randomInd = qran() % i;
        Card temp = currDeck.data[i];
        currDeck.data[i] = currDeck.data[randomInd];
        currDeck.data[randomInd] = temp;
    }
    currDeck.dataInd = 0;
}

Card drawCard(){
    if(currDeck.dataInd == 51){
        //ran out of cards, reshuffle
        Terminal::reset();
        Terminal::log("Ran out of cards, reshuffling...");
        shuffle();
    }

    return currDeck.data[currDeck.dataInd++];
}

