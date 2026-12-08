#include "input.h"
Input input;
void Input::openPad() {
    if (pad || joy) return;
    for (int i = 0; i < SDL_NumJoysticks(); i++) { if (SDL_IsGameController(i)) { pad = SDL_GameControllerOpen(i); if (pad) { LOGF("controller: %s", SDL_GameControllerName(pad)); return; } } }
    if (SDL_NumJoysticks() > 0) { joy = SDL_JoystickOpen(0); if (joy) LOGF("raw joystick (no mapping): %s", SDL_JoystickName(joy)); }
}
void Input::init() { SDL_GameControllerEventState(SDL_ENABLE); openPad(); }
void Input::shutdown() { if (pad) SDL_GameControllerClose(pad); if (joy) SDL_JoystickClose(joy); pad = nullptr; joy = nullptr; }
void Input::poll(float dt) {
    SDL_Event e; screenshot = false;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) quit = true;
        else if (e.type == SDL_CONTROLLERDEVICEADDED || e.type == SDL_JOYDEVICEADDED) openPad();
        else if (e.type == SDL_CONTROLLERDEVICEREMOVED) { if (pad) SDL_GameControllerClose(pad); pad = nullptr; }
        else if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_F12) screenshot = true;
    }
    memcpy(prev, down, sizeof down); bool d[B_COUNT] = {};
    const Uint8* k = SDL_GetKeyboardState(nullptr);
    d[B_UP] = k[SDL_SCANCODE_UP]; d[B_DOWN] = k[SDL_SCANCODE_DOWN]; d[B_LEFT] = k[SDL_SCANCODE_LEFT]; d[B_RIGHT] = k[SDL_SCANCODE_RIGHT];
    d[B_A] = k[SDL_SCANCODE_Z] || k[SDL_SCANCODE_RETURN]; d[B_B] = k[SDL_SCANCODE_X] || k[SDL_SCANCODE_ESCAPE]; d[B_X] = k[SDL_SCANCODE_A]; d[B_Y] = k[SDL_SCANCODE_S];
    d[B_L] = k[SDL_SCANCODE_Q]; d[B_R] = k[SDL_SCANCODE_W]; d[B_START] = k[SDL_SCANCODE_SPACE]; d[B_SELECT] = k[SDL_SCANCODE_TAB]; d[B_L2] = k[SDL_SCANCODE_1]; d[B_R2] = k[SDL_SCANCODE_2];
    if (pad) {
        auto b = [&](SDL_GameControllerButton x) { return SDL_GameControllerGetButton(pad, x) != 0; };
        d[B_UP] |= b(SDL_CONTROLLER_BUTTON_DPAD_UP); d[B_DOWN] |= b(SDL_CONTROLLER_BUTTON_DPAD_DOWN); d[B_LEFT] |= b(SDL_CONTROLLER_BUTTON_DPAD_LEFT); d[B_RIGHT] |= b(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
        d[B_A] |= b(SDL_CONTROLLER_BUTTON_A); d[B_B] |= b(SDL_CONTROLLER_BUTTON_B); d[B_X] |= b(SDL_CONTROLLER_BUTTON_X); d[B_Y] |= b(SDL_CONTROLLER_BUTTON_Y);
        d[B_L] |= b(SDL_CONTROLLER_BUTTON_LEFTSHOULDER); d[B_R] |= b(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER); d[B_START] |= b(SDL_CONTROLLER_BUTTON_START); d[B_SELECT] |= b(SDL_CONTROLLER_BUTTON_BACK);
        d[B_L2] |= SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 12000; d[B_R2] |= SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 12000;
        int ax = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX), ay = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY);
        d[B_LEFT] |= ax < -16000; d[B_RIGHT] |= ax > 16000; d[B_UP] |= ay < -16000; d[B_DOWN] |= ay > 16000;
    } else if (joy) {   // unmapped fallback: common handheld ordering A,B,X,Y,L,R,Select,Start
        auto b = [&](int i) { return i < SDL_JoystickNumButtons(joy) && SDL_JoystickGetButton(joy, i); };
        d[B_A] |= b(0); d[B_B] |= b(1); d[B_X] |= b(2); d[B_Y] |= b(3); d[B_L] |= b(4); d[B_R] |= b(5); d[B_SELECT] |= b(6); d[B_START] |= b(7);
        if (SDL_JoystickNumHats(joy) > 0) { Uint8 h = SDL_JoystickGetHat(joy, 0); d[B_UP] |= h & SDL_HAT_UP; d[B_DOWN] |= h & SDL_HAT_DOWN; d[B_LEFT] |= h & SDL_HAT_LEFT; d[B_RIGHT] |= h & SDL_HAT_RIGHT; }
        if (SDL_JoystickNumAxes(joy) > 1) { int ax = SDL_JoystickGetAxis(joy, 0), ay = SDL_JoystickGetAxis(joy, 1); d[B_LEFT] |= ax < -16000; d[B_RIGHT] |= ax > 16000; d[B_UP] |= ay < -16000; d[B_DOWN] |= ay > 16000; }
    }
    for (int i = 0; i < B_COUNT; i++) d[i] |= inj[i];
    if (swapAB) { std::swap(d[B_A], d[B_B]); std::swap(d[B_X], d[B_Y]); }
    for (int i = 0; i < B_COUNT; i++) {
        down[i] = d[i]; fire[i] = false;
        if (down[i] && !prev[i]) { fire[i] = true; holdT[i] = 0; nextRep[i] = 0.32f; }
        else if (down[i]) { holdT[i] += dt; if (i <= B_RIGHT && holdT[i] >= nextRep[i]) { fire[i] = true; nextRep[i] += holdT[i] > 1.2f ? 0.04f : 0.09f; } }
        else holdT[i] = 0;
    }
}
