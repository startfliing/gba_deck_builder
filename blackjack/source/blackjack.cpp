#include "blackjack.hpp"
#include "terminal.hpp"

Hand playerHand;
Hand dealerHand;

int handValue(const Hand& hand){
    int value = 0;
    int aceCount = 0;
    for(int i = 0; i < hand.cardCount; i++){
        int cardValue = hand.cards[i].value;
        if(cardValue > 10) cardValue = 10;
        if(cardValue == 1) aceCount++;
        value += cardValue;
    }
    while(aceCount > 0 && value + 10 <= 21){
        value += 10;
        aceCount--;
    }
    return value;
}

void hit(Hand* hand){
    if(hand->cardCount < 11){
        hand->cards[hand->cardCount] = drawCard();
        hand->cardCount++;
    }else{
        //can't draw anymore cards
        Terminal::log("Can't draw anymore cards");
    }
}

void printCard(const Card& card){
    Terminal::log("%% of %%", VALUES[card.value-1], SUITS[card.suit]);
}

void printHand(const Hand& hand){
    for(int i = 0; i < hand.cardCount; i++){
        printCard(hand.cards[i]);
    }
    Terminal::log("Hand value: %%", handValue(hand));
}

void exitGame(){
    Terminal::log("Press START button to play again!");
    key_poll();
    while(!key_hit(KEY_START)){
        key_poll();
        vid_vsync();
    }
    Terminal::reset();
    key_poll();
}

void deal(){
    shuffle();
    shuffle();
    playerHand.cardCount = 0;
    dealerHand.cardCount = 0;
    hit(&playerHand);
    hit(&playerHand);
    hit(&dealerHand);
    hit(&dealerHand);
}

int play(){
    key_poll();
    deal();

    Terminal::log("Dealer has a");
    printCard(dealerHand.cards[0]);
    Terminal::log("Your hand has");
    printHand(playerHand);

    Terminal::log("Press A to Hit and B to Stand");

    //Player Turn begins
    bool playerHitting = true;
    while(playerHitting){

        if(key_hit(KEY_A)){
            hit(&playerHand);
            Terminal::reset();
            printHand(playerHand);
            if(handValue(playerHand) > 21){
                Terminal::log("Player busted!");
                exitGame();
                return -1;
            }else{
                Terminal::log("Press A to Hit and B to Stand");
            }
        }

        if(key_hit(KEY_B)) playerHitting = false;

        key_poll();
        vid_vsync();
    }

    Terminal::log("Dealer's turn");
    key_poll();
    while(handValue(dealerHand) < 17){
        hit(&dealerHand);
        if(handValue(dealerHand) > 21){
            Terminal::log("Dealer busted!");
            printHand(dealerHand);
            exitGame();
            return 1;
        }
    }

    Terminal::log("Dealer stands with");
    printHand(dealerHand);

    key_poll();

    int playerValue = handValue(playerHand);
    int dealerValue = handValue(dealerHand);
    if(playerValue > dealerValue){
        Terminal::log("Player wins!");
    }else if(dealerValue > playerValue){
        Terminal::log("Dealer wins!");
    }else{
        Terminal::log("It's a tie!");
    }

    exitGame();
    return playerValue - dealerValue;
}