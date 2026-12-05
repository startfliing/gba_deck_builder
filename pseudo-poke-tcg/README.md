# Important Note

this is a VERY simple TCG, most similar to Pokemon TCG. It will be missing lots of Pokemon VCG features features including, but not limited to:
- No evolutions
- No trainer cards

# How to play

You play a Plantman deck against a simple AI playing a Waterman deck. Use UP/DOWN to move through a list, A to select and B to go back.

- Decks are 60 cards: 24 Monster and 36 energy. Each player sets aside `PRIZE_COUNT` prize cards (see `deck.hpp`, currently 1).
- Turn 0: both players choose a starting Monster from their hand (no attacks).
- Each turn: draw a card, then in any order play Monster to the bench (up to 5), attach one energy, and retreat once (discarding energy equal to the retreat cost). Attacking ends the turn.
- Damage: weakness doubles it, resistance subtracts 20. A Monster with 0 HP faints and the attacker takes a prize.
- You win by taking all your prizes. You lose if you have no Monster in play, or cannot draw at the start of your turn.