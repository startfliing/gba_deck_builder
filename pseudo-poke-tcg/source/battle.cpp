#include "battle.hpp"
#include "terminal.hpp"

// indexed by TYPES_ENUM
static const char* TYPE_LABELS[5] = { "Any", "Fire", "Water", "Grass", "Electric" };

//---------------------------------------------------------------------------------
// Input helpers
//---------------------------------------------------------------------------------

// draws the line for option `index`; called again every time the selection changes
typedef void (*OptionDrawer)(const void* ctx, int index);

static void waitForA(){
    Terminal::log("Press A to continue");
    key_poll();
    while(!key_hit(KEY_A)){
        qran();
        vid_vsync();
        key_poll();
    }
}

// UP/DOWN cycles through the options, A selects. Returns the index, or -1 if cancelled with B.
static int choose(const char* prompt, int count, OptionDrawer draw, const void* ctx, bool cancellable){
    if(cancellable) Terminal::log("%% (B: back)", prompt);
    else Terminal::log(prompt);

    int curr = 0;
    draw(ctx, curr);
    key_poll();
    while(true){
        qran();
        vid_vsync();
        key_poll();

        if(key_hit(KEY_A)) return curr;
        if(cancellable && key_hit(KEY_B)) return -1;

        int step = (key_hit(KEY_DOWN) ? 1 : 0) - (key_hit(KEY_UP) ? 1 : 0);
        if(step != 0){
            curr = wrap(curr + step, 0, count);
            Terminal::eraseLine();
            draw(ctx, curr);
        }
    }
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

//---------------------------------------------------------------------------------
// Option lists
//---------------------------------------------------------------------------------

struct CardList {
    const Deck* deck;
    int count;
    int handIndex[DECK_SIZE];
};

static void buildHandList(const Deck* deck, CARD_KIND kind, CardList* list){
    list->deck = deck;
    list->count = 0;
    for(int i = 0; i < deck->cardsInHandCt; i++){
        if(deck->hand[i]->kind == kind) list->handIndex[list->count++] = i;
    }
}

static void drawHandOption(const void* ctx, int i){
    const CardList* list = (const CardList*)ctx;
    const B_Card* card = list->deck->hand[list->handIndex[i]];
    if(card->kind == CARD_KIND::MONSTER_CARD){
        Terminal::log("%%/%%: %% HP %%", i + 1, list->count, NAMES[card->id], card->hitpoints);
    }else{
        Terminal::log("%%/%%: %%", i + 1, list->count, NAMES[card->id]);
    }
}

// Monster in play, starting at `first` (0 = including the active card, 1 = bench only)
struct PlayList {
    const Deck* deck;
    int first;
    int count;
};

static void drawPlayOption(const void* ctx, int i){
    const PlayList* list = (const PlayList*)ctx;
    const Card* card = &list->deck->cardsInPlay[list->first + i];
    Terminal::log("%%/%%: %% %%/%% En %%", i + 1, list->count, NAMES[card->base_card->id],
                  card->hpRemaining, card->base_card->hitpoints, card->energyCount);
}

//---------------------------------------------------------------------------------
// Moves and damage
//---------------------------------------------------------------------------------

static bool isMove(const Move& move){
    return move.damage > 0;
}

// BLANK in a move's requirements is satisfied by any energy
static bool canPayMove(const Card* card, const Move& move){
    bool used[MAX_ENERGY_ATTACHED] = {};
    int anyNeeded = 0;
    int reqCount = move.energyReqCount < MAX_ENERGY_REQ ? move.energyReqCount : MAX_ENERGY_REQ;

    for(int r = 0; r < reqCount; r++){
        TYPES_ENUM req = move.energyReq[r];
        if(req == TYPES_ENUM::BLANK){
            anyNeeded++;
            continue;
        }
        bool found = false;
        for(int e = 0; e < card->energyCount && !found; e++){
            if(!used[e] && card->energyAttached[e]->type == req){
                used[e] = true;
                found = true;
            }
        }
        if(!found) return false;
    }

    int unused = 0;
    for(int e = 0; e < card->energyCount; e++){
        if(!used[e]) unused++;
    }
    return unused >= anyNeeded;
}

static int calcDamage(const B_Card* attacker, const B_Card* defender, const Move& move){
    int damage = move.damage;
    if(defender->weakness == attacker->type) damage *= 2;
    if(defender->resistance == attacker->type) damage -= 20;
    return damage > 0 ? damage : 0;
}

struct MoveList {
    const Card* card;
    const B_Card* defender;
    int count;
    int moveIndex[MAX_MOVES];
};

static void buildMoveList(const Card* card, const B_Card* defender, MoveList* list){
    list->card = card;
    list->defender = defender;
    list->count = 0;
    for(int m = 0; m < MAX_MOVES; m++){
        const Move& move = card->base_card->moves[m];
        if(isMove(move) && canPayMove(card, move)) list->moveIndex[list->count++] = m;
    }
}

static void drawMoveOption(const void* ctx, int i){
    const MoveList* list = (const MoveList*)ctx;
    const Move& move = list->card->base_card->moves[list->moveIndex[i]];

    const char* cost[MAX_ENERGY_REQ];
    for(int k = 0; k < MAX_ENERGY_REQ; k++){
        cost[k] = (k < move.energyReqCount) ? TYPE_LABELS[move.energyReq[k]] : "";
    }
    if(move.energyReqCount == 0) cost[0] = "none";

    Terminal::log("%%/%%: %% dmg, cost %% %% %% %%", i + 1, list->count,
                  calcDamage(list->card->base_card, list->defender, move),
                  cost[0], cost[1], cost[2], cost[3]);
}

//---------------------------------------------------------------------------------
// Win / loss
//---------------------------------------------------------------------------------

bool firstHandValid(Deck* deck){
    // a starting hand needs at least one Monster to play as the active card
    for(int i = 0; i < deck->cardsInHandCt; i++){
        if(deck->hand[i]->kind == CARD_KIND::MONSTER_CARD) return true;
    }
    return false;
}

// beforeDraw: also lose when there is no card left to draw at the start of the turn
bool checkLossCondition(Deck* deck, bool beforeDraw = false){
    bool emptyDeck = beforeDraw && (deck->cardsInDeckCt >= DECK_SIZE);
    bool noCardsInPlay = (deck->cardsInPlayCt == 0);
    return emptyDeck || noCardsInPlay;
}

bool checkWinCondition(Deck* deck){
    return (deck->prizesLeft == 0);
}

//---------------------------------------------------------------------------------
// Board
//---------------------------------------------------------------------------------

static void showBoard(const Deck* me, const Deck* foe, int turnNumber, const char* note, const char* noteArg){
    Terminal::reset();
    Terminal::log("Turn %% %% %%", turnNumber, note, noteArg);

    const Card* foeActive = &foe->cardsInPlay[0];
    Terminal::log("Foe: %% %%/%% En %%", NAMES[foeActive->base_card->id],
                  foeActive->hpRemaining, foeActive->base_card->hitpoints, foeActive->energyCount);
    Terminal::log("Bench %% Prizes %% Hand %%", foe->cardsInPlayCt - 1, foe->prizesLeft, foe->cardsInHandCt);

    const Card* active = &me->cardsInPlay[0];
    Terminal::log("You: %% %%/%%", NAMES[active->base_card->id], active->hpRemaining, active->base_card->hitpoints);
    Terminal::log("Fire %% Water %% Grass %% Elec %%",
                  countEnergyOfType(active, TYPES_ENUM::FIRE), countEnergyOfType(active, TYPES_ENUM::WATER),
                  countEnergyOfType(active, TYPES_ENUM::GRASS), countEnergyOfType(active, TYPES_ENUM::ELECTRIC));
    Terminal::log("Bench %% Prizes %% Hand %% Deck %%", me->cardsInPlayCt - 1, me->prizesLeft,
                  me->cardsInHandCt, DECK_SIZE - me->cardsInDeckCt);
}

//---------------------------------------------------------------------------------
// Attacking
//---------------------------------------------------------------------------------

// the opponent's AI promotes the benched card with the most energy
static int pickAIActive(const Deck* deck){
    int best = 0;
    for(int i = 1; i < deck->cardsInPlayCt; i++){
        if(deck->cardsInPlay[i].energyCount > deck->cardsInPlay[best].energyCount) best = i;
    }
    return best;
}

static void promoteNewActive(Deck* deck, bool isHuman){
    int pick = 0;
    if(isHuman && deck->cardsInPlayCt > 1){
        PlayList list = { deck, 0, deck->cardsInPlayCt };
        pick = choose("Choose your new active:", list.count, drawPlayOption, &list, false);
    }else if(!isHuman){
        pick = pickAIActive(deck);
    }
    if(pick > 0) swapWithActive(deck, pick);
    Terminal::log("%% is now active!", NAMES[deck->cardsInPlay[0].base_card->id]);
}

static void performAttack(Deck* attacker, Deck* defender, int moveIndex, const char* label, bool defenderIsHuman){
    Card* atk = &attacker->cardsInPlay[0];
    Card* def = &defender->cardsInPlay[0];
    const Move& move = atk->base_card->moves[moveIndex];

    Terminal::log("%%: %% uses Move %%!", label, NAMES[atk->base_card->id], moveIndex + 1);
    if(def->base_card->weakness == atk->base_card->type) Terminal::log("It's super effective!");
    if(def->base_card->resistance == atk->base_card->type) Terminal::log("It's not very effective...");

    int damage = calcDamage(atk->base_card, def->base_card, move);
    def->hpRemaining -= damage;
    Terminal::log("%% takes %% damage!", NAMES[def->base_card->id], damage);

    if(def->hpRemaining > 0) return;

    Terminal::log("%% fainted!", NAMES[def->base_card->id]);
    removeFromPlay(defender, 0);
    if(takePrize(attacker)) Terminal::log("%%: prize taken! %% left", label, attacker->prizesLeft);

    // no need to promote if the game is already decided
    if(attacker->prizesLeft > 0 && defender->cardsInPlayCt > 0){
        promoteNewActive(defender, defenderIsHuman);
    }
}

//---------------------------------------------------------------------------------
// Turn 0: choose the starting Monster (no attacks, nothing else)
//---------------------------------------------------------------------------------

void firstTurnPlayer(Deck* playerDeck){
    CardList list;
    buildHandList(playerDeck, CARD_KIND::MONSTER_CARD, &list);

    Terminal::reset();
    int pick = choose("Select your first card:", list.count, drawHandOption, &list, false);

    const char* name = NAMES[playerDeck->hand[list.handIndex[pick]]->id];
    playMonster(playerDeck, list.handIndex[pick]);
    Terminal::log("You play %%!", name);
    waitForA();
}

void firstTurnOpponent(Deck* opponentDeck){
    CardList list;
    buildHandList(opponentDeck, CARD_KIND::MONSTER_CARD, &list);

    int pick = qran_range(0, list.count);
    const char* name = NAMES[opponentDeck->hand[list.handIndex[pick]]->id];
    playMonster(opponentDeck, list.handIndex[pick]);

    Terminal::reset();
    Terminal::log("Foe plays %%!", name);
    waitForA();
}

//---------------------------------------------------------------------------------
// Normal turns
//---------------------------------------------------------------------------------

enum Action { ACT_PLAY, ACT_ATTACH, ACT_RETREAT, ACT_ATTACK, ACT_END };

struct Menu {
    int count;
    Action actions[5];
    const char* labels[5];
};

static void addAction(Menu* menu, Action action, const char* label){
    menu->actions[menu->count] = action;
    menu->labels[menu->count] = label;
    menu->count++;
}

static void drawMenuOption(const void* ctx, int i){
    const Menu* menu = (const Menu*)ctx;
    Terminal::log("%%/%%: %%", i + 1, menu->count, menu->labels[i]);
}

// turn order: draw -> play Monster -> attach one energy -> retreat (once) -> attack (ends the turn)
void playerTurn(Deck* playerDeck, Deck* foeDeck, int turnNumber){
    if(turnNumber == 0){
        firstTurnPlayer(playerDeck);
        return;
    }

    B_Card* drawn = drawCard(playerDeck);
    playerDeck->hand[playerDeck->cardsInHandCt++] = drawn;

    const char* note = "- drew";
    const char* noteArg = NAMES[drawn->id];
    bool attached = false;
    bool retreated = false;

    while(true){
        showBoard(playerDeck, foeDeck, turnNumber, note, noteArg);
        note = "";
        noteArg = "";

        const Card* active = &playerDeck->cardsInPlay[0];
        CardList monster;
        CardList energy;
        buildHandList(playerDeck, CARD_KIND::MONSTER_CARD, &monster);
        buildHandList(playerDeck, CARD_KIND::ENERGY_CARD, &energy);
        MoveList moves;
        buildMoveList(active, foeDeck->cardsInPlay[0].base_card, &moves);

        Menu menu = {};
        if(monster.count > 0 && playerDeck->cardsInPlayCt < MAX_CARDS_IN_PLAY) addAction(&menu, ACT_PLAY, "Play Monster");
        if(!attached && energy.count > 0) addAction(&menu, ACT_ATTACH, "Attach energy");
        if(!retreated && playerDeck->cardsInPlayCt > 1 && active->energyCount >= active->base_card->retreatCost){
            addAction(&menu, ACT_RETREAT, "Retreat");
        }
        if(moves.count > 0) addAction(&menu, ACT_ATTACK, "Attack");
        addAction(&menu, ACT_END, "End turn");

        int pick = choose("Choose action:", menu.count, drawMenuOption, &menu, false);
        switch(menu.actions[pick]){
            case ACT_PLAY: {
                int card = choose("Play which Monster?", monster.count, drawHandOption, &monster, true);
                if(card < 0) break;
                note = "- played";
                noteArg = NAMES[playerDeck->hand[monster.handIndex[card]]->id];
                playMonster(playerDeck, monster.handIndex[card]);
                break;
            }
            case ACT_ATTACH: {
                int card = choose("Attach which energy?", energy.count, drawHandOption, &energy, true);
                if(card < 0) break;

                int target = 0;
                if(playerDeck->cardsInPlayCt > 1){
                    PlayList targets = { playerDeck, 0, playerDeck->cardsInPlayCt };
                    target = choose("Attach to which Monster?", targets.count, drawPlayOption, &targets, true);
                    if(target < 0) break;
                }
                if(attachEnergy(playerDeck, energy.handIndex[card], target)){
                    attached = true;
                    note = "- attached to";
                    noteArg = NAMES[playerDeck->cardsInPlay[target].base_card->id];
                }else{
                    note = "- can't attach there";
                }
                break;
            }
            case ACT_RETREAT: {
                PlayList bench = { playerDeck, 1, playerDeck->cardsInPlayCt - 1 };
                int target = choose("Retreat to which Monster?", bench.count, drawPlayOption, &bench, true);
                if(target < 0) break;

                // retreat cost is paid by discarding the most recently attached energy
                playerDeck->cardsInPlay[0].energyCount -= playerDeck->cardsInPlay[0].base_card->retreatCost;
                swapWithActive(playerDeck, target + 1);
                retreated = true;
                note = "- retreated to";
                noteArg = NAMES[playerDeck->cardsInPlay[0].base_card->id];
                break;
            }
            case ACT_ATTACK: {
                int move = choose("Use which move?", moves.count, drawMoveOption, &moves, true);
                if(move < 0) break;
                performAttack(playerDeck, foeDeck, moves.moveIndex[move], "You", false);
                waitForA();
                return;
            }
            case ACT_END:
                return;
        }
    }
}

// the opponent plays every Monster it can, attaches one energy to its active card and attacks with its strongest move
void opponentTurn(Deck* opponentDeck, Deck* foeDeck, int turnNumber){
    if(turnNumber == 0){
        firstTurnOpponent(opponentDeck);
        return;
    }

    B_Card* drawn = drawCard(opponentDeck);
    opponentDeck->hand[opponentDeck->cardsInHandCt++] = drawn;

    Terminal::reset();
    Terminal::log("Turn %% - Foe's turn", turnNumber);

    // play Monster to the bench
    for(int i = 0; i < opponentDeck->cardsInHandCt && opponentDeck->cardsInPlayCt < MAX_CARDS_IN_PLAY; ){
        if(opponentDeck->hand[i]->kind == CARD_KIND::MONSTER_CARD){
            Terminal::log("Foe plays %%.", NAMES[opponentDeck->hand[i]->id]);
            playMonster(opponentDeck, i);
        }else{
            i++;
        }
    }

    // attach one energy, preferring a type the active card's moves ask for
    Card* active = &opponentDeck->cardsInPlay[0];
    int energyIndex = -1;
    for(int i = 0; i < opponentDeck->cardsInHandCt; i++){
        if(opponentDeck->hand[i]->kind != CARD_KIND::ENERGY_CARD) continue;
        if(energyIndex < 0) energyIndex = i;
        for(int m = 0; m < MAX_MOVES; m++){
            for(int r = 0; r < active->base_card->moves[m].energyReqCount; r++){
                if(active->base_card->moves[m].energyReq[r] == opponentDeck->hand[i]->type) energyIndex = i;
            }
        }
    }
    if(energyIndex >= 0){
        const char* name = NAMES[opponentDeck->hand[energyIndex]->id];
        if(attachEnergy(opponentDeck, energyIndex, 0)) Terminal::log("Foe attaches %%.", name);
    }

    // attack with the move that does the most damage
    MoveList moves;
    buildMoveList(active, foeDeck->cardsInPlay[0].base_card, &moves);
    if(moves.count > 0){
        int best = moves.moveIndex[0];
        for(int i = 1; i < moves.count; i++){
            const B_Card* attackerBase = active->base_card;
            const B_Card* defenderBase = foeDeck->cardsInPlay[0].base_card;
            if(calcDamage(attackerBase, defenderBase, attackerBase->moves[moves.moveIndex[i]]) >
               calcDamage(attackerBase, defenderBase, attackerBase->moves[best])){
                best = moves.moveIndex[i];
            }
        }
        performAttack(opponentDeck, foeDeck, best, "Foe", true);
    }else{
        Terminal::log("Foe can't attack.");
    }
    waitForA();
}

void takeTurn(Deck* deck, Deck* foe, int turnNumber, bool isPlayer){
    if(isPlayer){
        playerTurn(deck, foe, turnNumber);
    }else{
        opponentTurn(deck, foe, turnNumber);
    }
}

//---------------------------------------------------------------------------------
// Game
//---------------------------------------------------------------------------------

// returns the index (0 or 1) of the winning deck, or -1 while the game is still going
static int findWinner(Deck* decks[2], const char** reason){
    for(int i = 0; i < 2; i++){
        if(checkWinCondition(decks[i])){
            *reason = "All prizes taken!";
            return i;
        }
    }
    for(int i = 0; i < 2; i++){
        if(checkLossCondition(decks[i])){
            *reason = "No Monster left in play!";
            return 1 - i;
        }
    }
    return -1;
}

// returns 1 if the player wins, -1 if the opponent wins
int play(){
    key_poll();
    initializeDecks();

    // flip a coin to decide who goes first
    bool playerMovesFirst = (qran() % 2 == 0);

    // shuffle and draw, reshuffling until the starting hand has a Monster to play
    Deck* both[2] = { &playerDeck, &opponentDeck };
    for(int i = 0; i < 2; i++){
        do{
            shuffle(both[i], true);
            drawHand(both[i]);
        }while(!firstHandValid(both[i]));
        setupPrizes(both[i]);
    }

    Deck* decks[2] = { playerMovesFirst ? &playerDeck : &opponentDeck, playerMovesFirst ? &opponentDeck : &playerDeck };
    bool isPlayer[2] = { playerMovesFirst, !playerMovesFirst };

    Terminal::reset();
    Terminal::log(playerMovesFirst ? "You go first!" : "Foe goes first!");
    waitForA();

    // turn 0: both players choose their starting Monster
    for(int i = 0; i < 2; i++){
        takeTurn(decks[i], decks[1 - i], 0, isPlayer[i]);
    }

    // after both players have taken their turn, the turn number is incremented
    int turnCt = 1;
    int winner = -1;
    const char* reason = "";
    while(winner < 0){
        for(int i = 0; i < 2 && winner < 0; i++){
            if(checkLossCondition(decks[i], true)){
                winner = 1 - i;
                reason = "Out of cards to draw!";
                break;
            }
            takeTurn(decks[i], decks[1 - i], turnCt, isPlayer[i]);
            winner = findWinner(decks, &reason);
        }
        turnCt++;
    }

    bool playerWon = isPlayer[winner];
    Terminal::reset();
    Terminal::log(playerWon ? "You win!" : "You lose!");
    Terminal::log(reason);
    exitGame();
    return playerWon ? 1 : -1;
}
