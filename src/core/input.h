#pragma once
#include <SDL.h>
#include "util.h"
enum Btn { B_UP, B_DOWN, B_LEFT, B_RIGHT, B_A, B_B, B_X, B_Y, B_L, B_R, B_START, B_SELECT, B_L2, B_R2, B_COUNT };
class Input {
public:
    bool swapAB = false; bool quit = false; bool screenshot = false;
    void init(); void shutdown(); void poll(float dt);          // call once per frame
    bool pressed(Btn b) const { return down[b] && !prev[b]; }
    bool released(Btn b) const { return !down[b] && prev[b]; }
    bool held(Btn b) const { return down[b]; }
    bool rep(Btn b) const { return fire[b]; }                   // pressed OR auto-repeat (navigation)
    bool any() const { for (int i = 0; i < B_COUNT; i++) if (pressed((Btn)i)) return true; return false; }
    float heldTime(Btn b) const { return holdT[b]; }
    void inject(Btn b, bool d) { inj[b] = d; }                   // used by the scripted demo/test runner
    void resetInject() { for (auto& x : inj) x = false; }
private:
    bool down[B_COUNT] = {}, prev[B_COUNT] = {}, fire[B_COUNT] = {}, inj[B_COUNT] = {}; float holdT[B_COUNT] = {}, nextRep[B_COUNT] = {};
    SDL_GameController* pad = nullptr; SDL_Joystick* joy = nullptr; void openPad();
};
extern Input input;
