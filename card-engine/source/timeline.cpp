#include "timeline.hpp"


bool Timeline::addTransform(Transform target, u16 frames) {
    if (count == MAX_STEPS || frames == 0) return false;
    steps[count++] = {StepType::Transform, frames, target, false};
    return true;
}

bool Timeline::addWait(u16 frames) {
    if (count == MAX_STEPS || frames == 0) return false;
    steps[count++] = {StepType::Wait, frames, {}, false};
    return true;
}

bool Timeline::addFlip(u16 frames) {
    if (count == MAX_STEPS || frames == 0) return false;
    steps[count++] = {StepType::Flip, frames, {}, false};
    return true;
}

bool Timeline::addSetFace(bool faceDown) {
    if (count == MAX_STEPS) return false;
    steps[count++] = {StepType::SetFace, 0, {}, faceDown};
    return true;
}

// Call once per frame. Returns true when the timeline is complete.
bool Timeline::update(CardVisual& card) {
    // Instant steps are applied before the next timed step.
    while (index < count && steps[index].type == StepType::SetFace) {
        card.faceDown = steps[index].faceDown;
        ++index;
    }

    if (index == count) return true;

    Step step = steps[index];

    if (elapsed == 0 && (step.type == StepType::Transform || step.type == StepType::Flip)) {
        start = {card.x, card.y, card.angle, card.width};
        startHeight = card.height;
    }

    ++elapsed;

    if (step.type == StepType::Transform) {
        card.x = lerp(start.x, step.target.x, elapsed, step.frames);
        card.y = lerp(start.y, step.target.y, elapsed, step.frames);
        card.angle = lerp(start.angle, step.target.angle, elapsed, step.frames);
        card.width = lerp(start.width, step.target.width, elapsed, step.frames);
    }

    if (step.type == StepType::Flip) {
        u16 midpoint = (step.frames + 1) / 2;
        int edgeWidth = start.width / 16 < 3 ? 3 : start.width / 16;
        int liftedHeight = startHeight + startHeight / 8;

        if (elapsed <= midpoint) {
            card.width = lerp(start.width, edgeWidth, elapsed, midpoint);
            card.height = lerp(startHeight, liftedHeight, elapsed, midpoint);
        } else {
            card.width = lerp(edgeWidth, start.width, elapsed - midpoint, step.frames - midpoint);
            card.height = lerp(liftedHeight, startHeight, elapsed - midpoint, step.frames - midpoint);
        }
        card.width = (card.width) * card.height / startHeight;

        if (elapsed == midpoint) {
            card.faceDown = !card.faceDown;
        }
        if (elapsed == step.frames) {
            card.width = start.width;
            card.height = startHeight;
        }
    }

    if (elapsed == step.frames) {
        elapsed = 0;
        ++index;
    }

    return index == count;
}

int Timeline::lerp(int from, int to, u16 elapsed, u16 frames) {
    return from + (
        (to - from) * elapsed / frames
    );
}

// Call once per frame for every visible card.
void updateAnimatedCard(AnimatedCard& card) {
    if (card.animating && card.timeline.update(card.visual)) {
        card.animating = false;
    }

    updateCardSprite(&card.sprite, card.visual);
}
