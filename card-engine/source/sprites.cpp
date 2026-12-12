#include "sprites.hpp"

OBJ_ATTR buffer[128];
OBJ_AFFINE* affineBuffer = (OBJ_AFFINE*)buffer;
int sprite_ct = 0;

void updateOAM(){
    oam_copy(obj_mem, buffer, 32);
    obj_aff_copy(obj_aff_mem, affineBuffer, 32);
}

int getCardInd(Card card){
    return (((card.value-1)*4) + card.suit + 1)*8;
}

void loadCardTiles(card_sprite cs){
    int tileIndex = cs.faceDown ? 0 : getCardInd(cs.card);
    for(int i = 0; i < 4; i++){
        //build each row of tile [0, (i*2), i]
        int rowStart = (i*4)+(cs.spriteInd*16);
        tile_mem_obj[1][rowStart] = tile_mem_obj[0][511];
        tile_mem_obj[1][rowStart+1] = tile_mem_obj[0][tileIndex+(i*2)];
        tile_mem_obj[1][rowStart+2] = tile_mem_obj[0][tileIndex+(i*2)+1];
        tile_mem_obj[1][rowStart+3] = tile_mem_obj[0][511];
    }
}

void flipCard(card_sprite* cs){
    cs->faceDown = !cs->faceDown;
    loadCardTiles(*cs);
}

card_sprite buildCardSprite(Card card){
    card_sprite cs;
    cs.card = card;
    cs.faceDown = false;
    cs.sprite = &buffer[31-sprite_ct];
    cs.spriteInd = sprite_ct;
    //build card tiles at index 256...?
    loadCardTiles(cs);
    //build OBJ_ATTR
    obj_set_attr(cs.sprite, 
        ATTR0_BUILD(20,0,0,1,0,0,0),
        ATTR1_BUILDA(20,2,31-sprite_ct),
        ATTR2_BUILD(512+(sprite_ct*16),0,0)
    );

    //init OBJ_AFFINE
    cs.affine = &affineBuffer[31-sprite_ct];
    obj_aff_identity(cs.affine);
    sprite_ct++;
    return cs;
}

void updateCardSprite(card_sprite* cs, CardVisual& cv){
    // Double-size affine sprites have a 64x64 canvas around the 32x32 image.
    obj_set_pos(cs->sprite, (cv.x >> 8), (cv.y >> 8));
    obj_aff_rotscale(cs->affine, 65536 / cv.width, 65536 / cv.height, cv.angle);
    if(cs->faceDown != cv.faceDown) flipCard(cs);
}
