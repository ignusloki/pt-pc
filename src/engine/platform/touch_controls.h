#pragma once

// On-screen controls for phones and tablets (docs/mobile.md). Walking and menu
// buttons use a virtual pad. Look drags and survival actions go to the game.
// Using a real controller hides the overlay until the next touch.

#include <SDL3/SDL.h>

#include <glm/vec2.hpp>

#include <cstdint>
#include <map>

struct ImDrawList;

namespace pt {

class VirtualPads;
struct InputState;

class TouchControls {
public:
    enum class Layout { Game, Menu, StreetPause, StreetSettings, Survival, Offer, Retry, Blocked };
    enum class ReloadState { Ready, Busy, Loading, Full, NoAmmo, NoGun };

    static bool Wanted();  // touch platforms, or PT_TOUCH=1

    void Attach(VirtualPads& pads, int slot);
    void ProcessEvent(const SDL_Event& event, SDL_Window* window);
    void Draw(ImDrawList* list, float width, float height);
    // the look drags since the last call, in screen heights (x right, y down)
    glm::vec2 TakeLook();
    void Reset();
    bool TakeColumn();
    bool TakeHouse();
    void SetLayout(Layout layout);
    void SetReloadState(int weapon, ReloadState state);
    // Merge once per simulation tick, even when several frames precede a tick.
    void ApplySurvivalInput(InputState& input, float dt);

private:
    enum class Role { None, Button, Move, Look };
    struct Finger {
        Role role = Role::None;
        int button = -1;
        float x0 = 0, y0 = 0, x = 0, y = 0;  // pixels
    };

    void Begin(SDL_FingerID id, float x, float y);
    void Move(SDL_FingerID id, float x, float y);
    void End(SDL_FingerID id, bool cancelled, float x, float y);
    void Publish();
    bool ButtonHeld(int index) const;
    bool Visible() const;
    void ButtonCentre(int index, float& x, float& y, float& r) const;

    VirtualPads* pads_ = nullptr;
    int slot_ = -1;
    float width_ = 1, height_ = 1;
    SDL_Rect safe_{0, 0, 1, 1};
    Layout layout_ = Layout::Game;
    uint32_t survival_pressed_ = 0;
    bool column_ = false;
    bool house_ = false;
    ReloadState reload_state_ = ReloadState::Ready;
    int weapon_ = -1;
    float reload_wait_ = 0.0f;
    std::map<SDL_FingerID, Finger> fingers_;
    glm::vec2 look_{0.0f};
    Uint64 last_touch_ = 0;
    bool pad_in_use_ = false;
};

}
