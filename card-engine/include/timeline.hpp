#ifndef __TIMELINE__
#define __TIMELINE__

#include "tonc.h"
#include "sprites.hpp"

#define MAX_STEPS 8

struct Transform {
    int x;
    int y;
    int angle;
    int width;
};

enum class StepType {
    Transform,
    Wait,
    SetFace,
    Flip
};

struct Step {
    StepType type;
    u16 frames;
    Transform target;
    bool faceDown;
};

class Timeline {
public:
    bool addTransform(Transform target, u16 frames);
    bool addWait(u16 frames);
    bool addFlip(u16 frames);
    bool addSetFace(bool faceDown);

    // Call once per frame. Returns true when the timeline is complete.
    bool update(CardVisual& card);

private:
    static int lerp(int from, int to, u16 elapsed, u16 frames);

    Step steps[MAX_STEPS] = {};
    Transform start = {};
    int startHeight = 256;
    int count = 0;
    int index = 0;
    u16 elapsed = 0;
};

struct AnimatedCard {
    card_sprite sprite;
    CardVisual visual;
    Timeline timeline;
    bool animating = false;
};

void updateAnimatedCard(AnimatedCard& card);

#endif