#include "engine/platform/touch_controls.h"
#include "engine/platform/input.h"
#include "engine/platform/virtual_pad.h"
#include <cassert>
#include <cmath>

int main() {
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
    pt::VirtualPads::UseOnlyVirtualDevices();
    assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD));
    auto* window = SDL_CreateWindow("touch test", 1000, 500, SDL_WINDOW_HIDDEN);
    assert(window);
    {
        pt::VirtualPads pads;
        pt::TouchControls touch;
        touch.Attach(pads, 3);
        auto* joystick = SDL_GetJoystickFromID(pads.Id(3));
        assert(joystick);
        using Layout = pt::TouchControls::Layout;
        const auto send = [&](Uint32 type, float x, float y, SDL_FingerID id = 42) {
            SDL_Event event{};
            event.type = type; event.tfinger.fingerID = id;
            event.tfinger.x = x; event.tfinger.y = y;
            touch.ProcessEvent(event, window);
        };
        const auto finger = [&](Uint32 type, float x, float y, SDL_FingerID id = 42) {
            send(type, x, y, id);
            SDL_UpdateJoysticks();
        };
        finger(SDL_EVENT_FINGER_DOWN, .1f, .5f);
        finger(SDL_EVENT_FINGER_MOTION, .2f, .5f);
        assert(SDL_GetJoystickAxis(joystick, SDL_GAMEPAD_AXIS_LEFTX) > 10000);
        // Interrupted touches must stop movement even without a finger-up event.
        SDL_Event event{}; event.type = SDL_EVENT_WILL_ENTER_BACKGROUND;
        touch.ProcessEvent(event, window); SDL_UpdateJoysticks();
        assert(SDL_GetJoystickAxis(joystick, SDL_GAMEPAD_AXIS_LEFTX) == 0);
        finger(SDL_EVENT_FINGER_DOWN, .1f, .5f);
        finger(SDL_EVENT_FINGER_MOTION, .2f, .5f);
        touch.SetLayout(Layout::Menu); SDL_UpdateJoysticks();
        assert(SDL_GetJoystickAxis(joystick, SDL_GAMEPAD_AXIS_LEFTX) == 0);
        finger(SDL_EVENT_FINGER_DOWN, .1f, .5f);
        finger(SDL_EVENT_FINGER_MOTION, .1f, .7f);
        assert(SDL_GetJoystickButton(joystick, SDL_GAMEPAD_BUTTON_DPAD_DOWN));
        finger(SDL_EVENT_FINGER_CANCELED, .1f, .7f);
        assert(!SDL_GetJoystickButton(joystick, SDL_GAMEPAD_BUTTON_DPAD_DOWN));
        finger(SDL_EVENT_FINGER_DOWN, .2f, .1f);
        assert(touch.TakeColumn());
        assert(!touch.TakeColumn());
        finger(SDL_EVENT_FINGER_CANCELED, .2f, .1f);
        touch.SetLayout(Layout::Game);
        finger(SDL_EVENT_FINGER_DOWN, .1f, .5f);
        finger(SDL_EVENT_FINGER_MOTION, .2f, .5f);
        event.type = SDL_EVENT_GAMEPAD_BUTTON_DOWN;
        event.gbutton.which = 0xffffffffu; // non-virtual hardware event
        touch.ProcessEvent(event, window); SDL_UpdateJoysticks();
        assert(SDL_GetJoystickAxis(joystick, SDL_GAMEPAD_AXIS_LEFTX) == 0);
        finger(SDL_EVENT_FINGER_DOWN, .7f, .5f);
        finger(SDL_EVENT_FINGER_MOTION, .75f, .5f);
        event.type = SDL_EVENT_WINDOW_FOCUS_LOST;
        touch.ProcessEvent(event, window);
        assert(touch.TakeLook().x == 0);

        const auto tick = [&] {
            pt::InputState state{};
            touch.ApplySurvivalInput(state, 1.0f / 60.0f);
            return state;
        };
        // The regular zoom button sends R1, a shove during survival. A layout
        // change must release the old virtual pad button before reusing its area.
        finger(SDL_EVENT_FINGER_DOWN, .92f, .57f);
        assert(SDL_GetJoystickButton(joystick, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER));
        assert(!tick().survival_held);
        touch.SetLayout(Layout::Survival);
        SDL_UpdateJoysticks();
        assert(!SDL_GetJoystickButton(joystick, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER));
        assert(!tick().survival_pressed);

        // Walk, hold aim, drag to track, and tap fire without releasing aim.
        finger(SDL_EVENT_FINGER_DOWN, .20f, .80f, 1);
        finger(SDL_EVENT_FINGER_MOTION, .20f, .65f, 1);
        finger(SDL_EVENT_FINGER_DOWN, .0825f, .445f, 2);
        auto state = tick();
        assert(state.survival_pressed == pt::kSurvivalAim && state.survival_held == pt::kSurvivalAim);
        finger(SDL_EVENT_FINGER_MOTION, .1325f, .425f, 2);
        const auto turn = touch.TakeLook();
        assert(std::abs(turn.x - .10f) < .001f && std::abs(turn.y + .02f) < .001f);
        finger(SDL_EVENT_FINGER_DOWN, .9175f, .545f, 3);
        state = tick();
        assert(state.survival_pressed == pt::kSurvivalFire);
        assert(state.survival_held == (pt::kSurvivalAim | pt::kSurvivalFire));
        assert(SDL_GetJoystickAxis(joystick, SDL_GAMEPAD_AXIS_LEFTY) < -10000);
        assert(!SDL_GetJoystickButton(joystick, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER));
        assert(!touch.TakeColumn());
        finger(SDL_EVENT_FINGER_MOTION, .80f, .55f, 3);
        assert(touch.TakeLook().x < -.2f);
        touch.SetLayout(Layout::Survival);
        state = tick();
        assert(!state.survival_pressed && state.survival_held == (pt::kSurvivalAim | pt::kSurvivalFire));
        finger(SDL_EVENT_FINGER_UP, .80f, .55f, 3);
        assert(tick().survival_held == pt::kSurvivalAim);
        finger(SDL_EVENT_FINGER_UP, .1325f, .425f, 2);
        finger(SDL_EVENT_FINGER_UP, .20f, .65f, 1);
        assert(!tick().survival_held);

        // A complete tap between simulation ticks must reach exactly one tick.
        const auto tap = [&](float x, float y, uint32_t expected) {
            finger(SDL_EVENT_FINGER_DOWN, x, y);
            finger(SDL_EVENT_FINGER_UP, x, y);
            const auto first = tick();
            assert(first.survival_pressed == expected && first.survival_held == expected);
            const auto next = tick();
            assert(!next.survival_pressed && !next.survival_held);
        };
        tap(.0825f, .445f, pt::kSurvivalAim);
        tap(.9175f, .545f, pt::kSurvivalFire);
        tap(.9275f, .33f, pt::kSurvivalReload);
        // A brief tap while drawing the same weapon waits until it can reload.
        using Reload = pt::TouchControls::ReloadState;
        touch.SetReloadState(1, Reload::Busy);
        tap(.9275f, .33f, 0);
        touch.SetReloadState(1, Reload::Ready);
        assert(tick().survival_pressed == pt::kSurvivalReload);
        assert(!tick().survival_pressed);
        // At low frame rates the shot and the following reload can arrive together.
        touch.SetReloadState(1, Reload::Full);
        finger(SDL_EVENT_FINGER_DOWN, .9175f, .545f);
        finger(SDL_EVENT_FINGER_UP, .9175f, .545f);
        finger(SDL_EVENT_FINGER_DOWN, .9275f, .33f);
        finger(SDL_EVENT_FINGER_UP, .9275f, .33f);
        assert(tick().survival_pressed == pt::kSurvivalFire);
        touch.SetReloadState(1, Reload::Ready);
        assert(tick().survival_pressed == pt::kSurvivalReload);
        assert(!tick().survival_pressed);
        // Never replay a stale reload on another gun, on retry or after a pause.
        touch.SetReloadState(1, Reload::Busy);
        tap(.9275f, .33f, 0);
        touch.SetReloadState(2, Reload::Ready);
        assert(!tick().survival_pressed);
        touch.SetReloadState(2, Reload::Busy);
        tap(.9275f, .33f, 0);
        for (int i = 0; i < 50; ++i) assert(!tick().survival_pressed);
        touch.SetReloadState(2, Reload::Ready);
        assert(!tick().survival_pressed);
        for (auto layout : {Layout::StreetPause, Layout::Retry, Layout::Blocked, Layout::Offer}) {
            touch.SetReloadState(2, Reload::Busy);
            tap(.9275f, .33f, 0);
            touch.SetLayout(layout);
            assert(!tick().survival_pressed);
            touch.SetLayout(Layout::Survival);
            touch.SetReloadState(2, Reload::Ready);
            assert(!tick().survival_pressed);
        }
        tap(.835f, .305f, pt::kSurvivalSwap);
        tap(.835f, .74f, pt::kSurvivalMelee);
        tap(.9275f, .76f, pt::kSurvivalUse);
        finger(SDL_EVENT_FINGER_DOWN, .9175f, .545f);
        finger(SDL_EVENT_FINGER_CANCELED, .9175f, .545f);
        assert(!tick().survival_pressed);

        // Two fingers on one button still constitute a single trigger pull.
        finger(SDL_EVENT_FINGER_DOWN, .9175f, .545f, 1);
        assert(tick().survival_pressed == pt::kSurvivalFire);
        finger(SDL_EVENT_FINGER_DOWN, .9175f, .545f, 2);
        finger(SDL_EVENT_FINGER_UP, .9175f, .545f, 1);
        state = tick();
        assert(!state.survival_pressed && state.survival_held == pt::kSurvivalFire);
        finger(SDL_EVENT_FINGER_CANCELED, .9175f, .545f, 2);
        assert(!tick().survival_held);

        // Never carry fire through a pause, upgrade selection, death or focus loss.
        for (auto layout : {Layout::Menu, Layout::Offer, Layout::Blocked, Layout::Retry, Layout::Game}) {
            finger(SDL_EVENT_FINGER_DOWN, .9175f, .545f);
            touch.SetLayout(layout);
            assert(!tick().survival_held);
            touch.SetLayout(Layout::Survival);
            finger(SDL_EVENT_FINGER_UP, .9175f, .545f);
            assert(!tick().survival_pressed);
        }
        for (Uint32 type : {SDL_EVENT_WILL_ENTER_BACKGROUND, SDL_EVENT_WINDOW_FOCUS_LOST, SDL_EVENT_GAMEPAD_BUTTON_DOWN}) {
            finger(SDL_EVENT_FINGER_DOWN, .0825f, .445f, 1);
            finger(SDL_EVENT_FINGER_DOWN, .9175f, .545f, 2);
            event = {};
            event.type = type;
            event.gbutton.which = 0xffffffffu;
            touch.ProcessEvent(event, window);
            state = tick();
            assert(!state.survival_held && !state.survival_pressed);
        }
        touch.SetLayout(Layout::Offer);
        tap(.9175f, .545f, 0);
        tap(.275f, .84f, pt::kSurvivalPick1);
        tap(.50f, .84f, pt::kSurvivalPick2);
        tap(.725f, .84f, pt::kSurvivalPick3);
        touch.SetLayout(Layout::Retry);
        tap(.91f, .77f, pt::kSurvivalFire);
        tap(.09f, .77f, pt::kSurvivalReload);
        for (auto layout : {Layout::Retry, Layout::StreetPause, Layout::StreetSettings}) {
            touch.SetLayout(layout);
            finger(SDL_EVENT_FINGER_DOWN, .9175f, .56f);
            assert(!touch.TakeHouse());
            assert(!SDL_GetJoystickButton(joystick, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER));
            finger(SDL_EVENT_FINGER_UP, .9175f, .56f);
            assert(touch.TakeHouse() && !touch.TakeHouse());
            assert(!touch.TakeColumn() && !tick().survival_pressed);
            finger(SDL_EVENT_FINGER_DOWN, .9175f, .56f);
            finger(SDL_EVENT_FINGER_CANCELED, .9175f, .56f);
            assert(!touch.TakeHouse());
            finger(SDL_EVENT_FINGER_DOWN, .9175f, .56f);
            finger(SDL_EVENT_FINGER_UP, .4f, .56f);
            assert(!touch.TakeHouse());
        }
        // A quick X tap can arrive in a single event pump. Keep its down edge
        // for the confirmation dialog, without leaving the button held.
        touch.SetLayout(Layout::StreetPause);
        SDL_FlushEvent(SDL_EVENT_JOYSTICK_BUTTON_DOWN);
        send(SDL_EVENT_FINGER_DOWN, .905f, .8f);
        send(SDL_EVENT_FINGER_UP, .905f, .8f);
        SDL_UpdateJoysticks();
        assert(SDL_HasEvent(SDL_EVENT_JOYSTICK_BUTTON_DOWN));
        assert(!SDL_GetJoystickButton(joystick, SDL_GAMEPAD_BUTTON_SOUTH));
        touch.SetLayout(Layout::Game);
        finger(SDL_EVENT_FINGER_DOWN, .92f, .57f);
        assert(SDL_GetJoystickButton(joystick, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER));
        assert(!tick().survival_pressed);
        finger(SDL_EVENT_FINGER_UP, .92f, .57f);
    }
    SDL_DestroyWindow(window);
    SDL_Quit();
}
