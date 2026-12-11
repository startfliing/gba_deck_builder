#include "blackjack.hpp"
#include "terminal.hpp"

#include "normal_deck.h"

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

int getCardInd(Card card){
    return (((card.value-1)*4) + card.suit + 1)*8;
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

OBJ_ATTR buffer[128];
OBJ_AFFINE* affineBuffer = (OBJ_AFFINE*)buffer;
int sprite_ct = 0;

void updateOAM(){
    oam_copy(obj_mem, buffer, sprite_ct);
    obj_aff_copy(obj_aff_mem, affineBuffer, sprite_ct);
}

struct card_sprite{
    OBJ_ATTR* sprite;
    OBJ_AFFINE* affine;
    int spriteInd;
    bool faceDown;
    Card card;
};

void loadCardTiles(card_sprite cs){
    int tileIndex = cs.faceDown ? 0 : getCardInd(cs.card);
    for(int i = 0; i < 4; i++){
        //build each row of tile [0, (i*2), i]
        int rowStart = (i*4)+(cs.spriteInd*8);
        tile_mem_obj[1][rowStart] = tile_mem_obj[0][511];
        tile_mem_obj[1][rowStart+1] = tile_mem_obj[0][tileIndex+(i*2)];
        tile_mem_obj[1][rowStart+2] = tile_mem_obj[0][tileIndex+(i*2)+1];
        tile_mem_obj[1][rowStart+3] = tile_mem_obj[0][511];
    }
}

card_sprite buildCard(Card card){
    card_sprite cs;
    cs.card = card;
    cs.faceDown = false;
    cs.sprite = &buffer[sprite_ct];
    cs.spriteInd = sprite_ct;
    //build card tiles at index 256...?
    loadCardTiles(cs);
    //build OBJ_ATTR
    obj_set_attr(cs.sprite, 
        ATTR0_BUILD(0,0,0,1,0,0,0),
        ATTR1_BUILDA(0,2,sprite_ct),
        ATTR2_BUILD(512+(sprite_ct*8),0,0)
    );

    //init OBJ_AFFINE
    cs.affine = &affineBuffer[sprite_ct];
    obj_aff_identity(cs.affine);
    sprite_ct++;
    return cs;
}

void moveCard(card_sprite cs, int x, int y){
    obj_set_pos(cs.sprite, x, y);
}

void rotateCard(card_sprite cs, int delta){
    obj_aff_rotate(cs.affine, delta);
}

void flipCard(card_sprite* cs){
    cs->faceDown = !cs->faceDown;
    loadCardTiles(*cs);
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

int play(){
    key_poll();
    deal();

    memcpy16(tile_mem_obj, normal_deckTiles, normal_deckTilesLen/2);
    LZ77UnCompVram(normal_deckPal, pal_obj_mem);

    irq_set(II_VBLANK, updateOAM, 0);

    oam_init(obj_mem, 128);

    Terminal::log("Dealer has a");
    printCard(dealerHand.cards[0]);
    Terminal::log("Your hand has");
    printHand(playerHand);

    Terminal::log("Press A to Hit and B to Stand");
    card_sprite dealerCardSprite = buildCard(dealerHand.cards[0]);

    //Player Turn begins
    bool playerHitting = true;
    int x = 0, y = 0, delta = 0;
    while(playerHitting){

        x += key_tri_horz();
        y += key_tri_vert();
        delta -= key_tri_shoulder()*64;

        moveCard(dealerCardSprite, x, y);
        rotateCard(dealerCardSprite, delta);
        if(key_hit(KEY_SELECT)) flipCard(&dealerCardSprite);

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