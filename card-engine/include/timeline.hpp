#ifndef __TIMELINE__
#define __TIMELINE__

#include "tonc.h"

#define MAX_STEPS 8

// Positions and scales use 8 fractional bits: 256 = 1.0.
struct CardVisual {
    int x;
    int y;
    int angle;  // Unwrapped: 65536 = one full revolution.
    int width;  // 256 = normal width; must be at least 3.
    int height; // 256 = normal height; must be at least 3.
    bool faceDown;
};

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

#endif