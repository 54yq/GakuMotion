#pragma once
// Tracked per binding, never global to the song or to the first actor.
struct MotionPoseStart {
    void* animator{};
    int frame{-1};
    float time{};
    bool initialized{};
    double published{}, retry{};

    void Accept(void* binding, int currentFrame, float currentTime, double now, bool scrub, bool isolated) {
        if (binding!=animator || scrub || !isolated) *this={};
        animator=binding; frame=currentFrame; time=currentTime; published=now;
    }
    bool Ready(double now, bool scrub) const {
        return animator && frame>=0 && !scrub && !initialized && now>=retry &&
            now>=published && now-published<=0.1;
    }
    void Complete(bool ok, double now) { initialized=ok; retry=now+2.0; }
};
