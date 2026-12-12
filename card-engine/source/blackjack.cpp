#include "blackjack.hpp"
#include "terminal.hpp"
#include "timeline.hpp"

#include "normal_deck.h"

Hand playerHand;
Hand dealerHand;

const CardVisual defaultCardVisual = {
    20 * 256, 20 * 256, // Deck position
    0,                  // Angle
    256,                // Normal width
    256,                // Normal height
    true                // Face down
};

AnimatedCard cardsInPlay[24]; // Maximum of 22 cards in play (11 for player, 11 for dealer)
int cardsInPlayCount = 0;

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

AnimatedCard buildCard(Card card){
    card_sprite cs = buildCardSprite(card);
    CardVisual cv = defaultCardVisual; 
    Timeline timeline = Timeline();
    return {cs, cv, timeline, true};
}

Card hit(Hand* hand){
    Card temp = drawCard();
    hand->cards[hand->cardCount] = temp;
    hand->cardCount++;
    return temp;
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

const Transform dealTransformations[4] = {
    {48 * 256, 96 * 256, 256<<9, 256},
    {72 * 256, 96 * 256, 256<<9, 256},
    {48 * 256, 32 * 256, 256<<9, 256},
    {72 * 256, 32 * 256, 256<<9, 256}
};

void deal(){
    shuffle();
    shuffle();
    playerHand.cardCount = 0;
    dealerHand.cardCount = 0;
    Hand* dealOrder[4] = {
        &playerHand,
        &playerHand,
        &dealerHand,
        &dealerHand
    }; 

    for(int i = 0; i < 4; i++){
        Card temp = hit(dealOrder[i]);
        cardsInPlay[i] = buildCard(temp);
        cardsInPlay[i].timeline.addWait(10*i);
        cardsInPlay[i].timeline.addTransform(dealTransformations[i], 24);
        cardsInPlay[i].timeline.addWait(6);
        if(i != 3) cardsInPlay[i].timeline.addFlip(16);
        cardsInPlayCount = i;
    }
    cardsInPlayCount++;
}


void deleteCard(card_sprite cs){
    cs.sprite->attr0 = ATTR0_HIDE;
    cs.sprite->attr1 = 0;
    cs.sprite->attr2 = 0;
    obj_aff_identity(cs.affine);
}

void exitGame(){
    Terminal::log("Press START button to play again!");
    key_poll();
    while(!key_hit(KEY_START)){
        key_poll();
        vid_vsync();
    }

    sprite_ct = 0;

    Terminal::reset();
    key_poll();
}





void addCardToHand(Hand* hand, AnimatedCard* card){
    int handCt = hand->cardCount;
    //get
    card->timeline.addTransform({
        (24 + (handCt*24)) * 256, 
        96 * 256, 
        256<<9, 
        256
    }, 24);
    card->timeline.addWait(6);
    card->timeline.addFlip(16);
}

void updateCards(){
    for(int i = 0; i < cardsInPlayCount; i++){
        updateAnimatedCard(cardsInPlay[i]);
    }
}

int play(){
    key_poll();
    oam_init(obj_mem, 128);
    oam_init(buffer, 128);

    deal();

    memcpy16(tile_mem_obj, normal_deckTiles, normal_deckTilesLen/2);
    LZ77UnCompVram(normal_deckPal, pal_obj_mem);

    irq_set(II_VBLANK, updateOAM, 0);

    Terminal::log("Dealer has a");
    printCard(dealerHand.cards[0]);
    Terminal::log("Your hand has");
    printHand(playerHand);

    Terminal::log("Press A to Hit and B to Stand");

    //Player Turn begins
    bool playerHitting = true;

    while(playerHitting){

        if(key_hit(KEY_A)){
            Card temp = hit(&playerHand);
            cardsInPlay[cardsInPlayCount] = buildCard(temp);
            addCardToHand(&playerHand, &cardsInPlay[cardsInPlayCount++]);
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

        updateCards();
        key_poll();
        VBlankIntrWait();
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