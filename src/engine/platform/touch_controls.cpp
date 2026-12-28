#include "engine/platform/touch_controls.h"

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <span>
#include <utility>

#include "engine/core/log.h"
#include "engine/platform/input.h"
#include "engine/platform/virtual_pad.h"

namespace pt {
namespace {

// Positions and radii use tenths of the screen height, measured from a safe
// corner (0 top left, 1 top right, 2 bottom left, 3 bottom right, 4 bottom centre).
struct ButtonDef {
    const char* label;
    float cx, cy, r;
    int corner;
    const char* button;  // VirtualPads button name, or null for a local action
    uint32_t survival = 0;
    bool house = false;
};

constexpr ButtonDef kPause{"II", 1.2f, 1.0f, 0.55f, 0, "options"};
constexpr ButtonDef kSettings{"PC", 2.6f, 1.0f, 0.5f, 0, "share"};
constexpr ButtonDef kAccept{"X", 1.9f, 2.0f, 0.95f, 3, "cross"};
constexpr ButtonDef kBack{"O", 3.9f, 1.3f, 0.7f, 3, "circle"};
constexpr ButtonDef kTab{"TAB", 4.0f, 1.0f, 0.55f, 0, nullptr};
constexpr ButtonDef kHouse{"HOUSE", 1.65f, 4.4f, 0.85f, 3, nullptr, 0, true};
constexpr ButtonDef kMenuButtons[] = {
    kPause, kSettings, kAccept, kBack, {"ZOOM", 1.6f, 4.3f, 0.75f, 3, "r1"}, kTab,
};
// In the original pause menu R1 opens the quit dialog. Never label that action ZOOM.
constexpr ButtonDef kStreetPauseButtons[] = {
    kPause, kSettings, kAccept, kBack, kHouse, {"QUIT", 4.3f, 1.0f, 0.6f, 0, nullptr},
};
constexpr ButtonDef kStreetSettingsButtons[] = {kPause, kSettings, kAccept, kBack, kHouse, kTab};
constexpr ButtonDef kSurvivalButtons[] = {
    kPause, kSettings,
    {"AIM",    1.65f, 5.55f, 0.88f, 2, nullptr, kSurvivalAim},
    {"FIRE",   1.65f, 4.55f, 0.96f, 3, nullptr, kSurvivalFire},
    {"RELOAD", 1.45f, 6.70f, 0.90f, 3, nullptr, kSurvivalReload},
    {"SWAP",   3.30f, 6.95f, 0.68f, 3, nullptr, kSurvivalSwap},
    {"USE",    1.45f, 2.40f, 0.70f, 3, nullptr, kSurvivalUse},
    {"SHOVE",  3.30f, 2.60f, 0.70f, 3, nullptr, kSurvivalMelee},
};
constexpr ButtonDef kOfferButtons[] = {
    kPause, kSettings,
    {"1", -4.5f, 1.6f, 0.7f, 4, nullptr, kSurvivalPick1},
    {"2",  0.0f, 1.6f, 0.7f, 4, nullptr, kSurvivalPick2},
    {"3",  4.5f, 1.6f, 0.7f, 4, nullptr, kSurvivalPick3},
};
constexpr ButtonDef kRetryButtons[] = {
    kPause, kSettings, kHouse,
    {"RETRY", 1.8f, 2.3f, 0.85f, 3, nullptr, kSurvivalFire},
    {"HUB",   1.8f, 2.3f, 0.85f, 2, nullptr, kSurvivalReload},
};

bool IsMenu(TouchControls::Layout layout) {
    using Layout = TouchControls::Layout;
    return layout == Layout::Menu || layout == Layout::StreetPause || layout == Layout::StreetSettings;
}

const char* ReloadLabel(TouchControls::ReloadState state) {
    using Reload = TouchControls::ReloadState;
    switch (state) {
    case Reload::Loading: return "LOADING";
    case Reload::Full: return "FULL";
    case Reload::NoAmmo: return "NO AMMO";
    case Reload::NoGun: return "NO GUN";
    case Reload::Ready:
    case Reload::Busy: return "RELOAD";
    }
    return "RELOAD";
}

std::span<const ButtonDef> Buttons(TouchControls::Layout layout) {
    using Layout = TouchControls::Layout;
    switch (layout) {
    case Layout::Menu: return kMenuButtons;
    case Layout::StreetPause: return kStreetPauseButtons;
    case Layout::StreetSettings: return kStreetSettingsButtons;
    case Layout::Survival: return kSurvivalButtons;
    case Layout::Offer: return kOfferButtons;
    case Layout::Retry: return kRetryButtons;
    case Layout::Blocked: return {};
    case Layout::Game: return std::span(kMenuButtons).first(std::size(kMenuButtons) - 1); // no TAB
    }
    return {};
}

}  // namespace

bool TouchControls::Wanted() {
    if (const char* env = std::getenv("PT_TOUCH"); env && *env) return *env != '0';
#if PT_IOS
    return true;
#else
    return false;
#endif
}

void TouchControls::Attach(VirtualPads& pads, int slot) {
    pads_ = &pads;
    slot_ = slot;
    if (!pads.Attach(slot, "ps5")) {
        LogWarn("touch controls: no virtual pad");
        pads_ = nullptr;
        return;
    }
    LogInfo("touch controls: on (virtual pad {})", slot);
}

bool TouchControls::Visible() const {
    // a real controller's buttons hide the overlay until the screen is touched again (only use counts: phones list keyboards
    // and remotes as gamepads)
    return pads_ && !pad_in_use_;
}

void TouchControls::ButtonCentre(int index, float& x, float& y, float& r) const {
    const float u = height_ / 10.0f;
    const ButtonDef& b = Buttons(layout_)[index];
    if (b.corner == 4) x = safe_.x + safe_.w * 0.5f + b.cx * u;
    else x = safe_.x + ((b.corner & 1) ? safe_.w - b.cx * u : b.cx * u);
    y = safe_.y + (b.corner >= 2 ? safe_.h - b.cy * u : b.cy * u);
    r = b.r * u;
}

void TouchControls::ProcessEvent(const SDL_Event& event, SDL_Window* window) {
    if (!pads_) return;
    static const bool debug = std::getenv("PT_DEBUG_TOUCH") != nullptr;
    if (debug && event.type >= SDL_EVENT_FINGER_DOWN && event.type <= SDL_EVENT_FINGER_CANCELED && event.type != SDL_EVENT_FINGER_MOTION) {
        LogInfo("touch: {} finger {:x} at {:.3f} {:.3f}, {} held before", event.type == SDL_EVENT_FINGER_DOWN ? "down" : event.type == SDL_EVENT_FINGER_UP ? "up" : "cancel",
                static_cast<uint64_t>(event.tfinger.fingerID), event.tfinger.x, event.tfinger.y, fingers_.size());
    }
    int w = 0, h = 0;
    SDL_GetWindowSize(window, &w, &h);  // points, as ImGui draws
    if (w > 0 && h > 0) {
        width_ = static_cast<float>(w);
        height_ = static_cast<float>(h);
    }
    if (!SDL_GetWindowSafeArea(window, &safe_)) safe_ = {0, 0, w, h};
    switch (event.type) {
        case SDL_EVENT_WILL_ENTER_BACKGROUND:
        case SDL_EVENT_WINDOW_FOCUS_LOST:
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
            Reset();
            break;
        case SDL_EVENT_GAMEPAD_REMOVED:
            pad_in_use_ = false;
            break;
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
            if (!SDL_IsJoystickVirtual(event.gbutton.which)) { Reset(); pad_in_use_ = true; }
            break;
        case SDL_EVENT_GAMEPAD_AXIS_MOTION:
            if (!SDL_IsJoystickVirtual(event.gaxis.which) && std::abs(static_cast<int>(event.gaxis.value)) > 16000) { Reset(); pad_in_use_ = true; }
            break;
        case SDL_EVENT_FINGER_DOWN:
            pad_in_use_ = false;
            Begin(event.tfinger.fingerID, event.tfinger.x * width_, event.tfinger.y * height_);
            break;
        case SDL_EVENT_FINGER_MOTION: Move(event.tfinger.fingerID, event.tfinger.x * width_, event.tfinger.y * height_); break;
        case SDL_EVENT_FINGER_UP:
        case SDL_EVENT_FINGER_CANCELED:
            End(event.tfinger.fingerID, event.type == SDL_EVENT_FINGER_CANCELED, event.tfinger.x * width_, event.tfinger.y * height_);
            break;
        default: break;
    }
}

void TouchControls::Begin(SDL_FingerID id, float x, float y) {
    if (layout_ == Layout::Blocked) return;
    last_touch_ = SDL_GetTicks();
    Finger f;
    f.x0 = f.x = x;
    f.y0 = f.y = y;
    float best = 1e9f;
    const auto buttons = Buttons(layout_);
    for (int i = 0; i < static_cast<int>(buttons.size()); ++i) {
        float cx, cy, r;
        ButtonCentre(i, cx, cy, r);
        const float d = std::hypot(x - cx, y - cy) / r;
        if (d < 1.25f && d < best) {
            best = d;
            f.role = Role::Button;
            f.button = i;
        }
    }
    if (f.role == Role::Button) {
        const auto& b = buttons[f.button];
        if (b.survival && !ButtonHeld(f.button)) survival_pressed_ |= b.survival;
        if (!b.button && !b.house && IsMenu(layout_)) column_ = true;
    } else {
        if (layout_ == Layout::Offer || layout_ == Layout::Retry) return;
        f.role = x < width_ * 0.45f ? Role::Move : Role::Look;
    }
    fingers_[id] = f;
    Publish();
}

void TouchControls::Move(SDL_FingerID id, float x, float y) {
    auto it = fingers_.find(id);
    if (it == fingers_.end()) return;
    if (IsMenu(layout_) && it->second.role != Role::Button) {
        const float dx = x - it->second.x0, dy = y - it->second.y0;
        pads_->SetButton(slot_, "up", dy < -height_ * 0.04f);
        pads_->SetButton(slot_, "down", dy > height_ * 0.04f);
        pads_->SetButton(slot_, "left", dx < -height_ * 0.04f);
        pads_->SetButton(slot_, "right", dx > height_ * 0.04f);
        return;
    }
    // Keep ownership of the original button while dragging to track a target.
    const bool steer = layout_ == Layout::Survival && it->second.role == Role::Button &&
                       (Buttons(layout_)[it->second.button].survival & (kSurvivalAim | kSurvivalFire));
    if (it->second.role == Role::Look || steer) {
        look_ += glm::vec2(x - it->second.x, y - it->second.y) / height_;
    }
    it->second.x = x;
    it->second.y = y;
    if (it->second.role == Role::Move) Publish();
}

void TouchControls::End(SDL_FingerID id, bool cancelled, float x, float y) {
    auto it = fingers_.find(id);
    if (it == fingers_.end()) return;
    const int button = it->second.button;
    fingers_.erase(it);
    if (button >= 0 && !ButtonHeld(button)) {
        const auto& b = Buttons(layout_)[button];
        if (cancelled) {
            survival_pressed_ &= ~b.survival;
        } else if (b.house) {
            float cx, cy, r;
            ButtonCentre(button, cx, cy, r);
            if (std::hypot(x - cx, y - cy) <= 1.25f * r) house_ = true;
        } else if (b.button) {
            // SDL defers virtual pad changes. Latch a quick tap's down event
            // before Publish replaces it with the release in the same frame.
            SDL_UpdateJoysticks();
        }
    }
    if (IsMenu(layout_)) for (const char* b : {"up", "down", "left", "right"}) pads_->SetButton(slot_, b, false);
    Publish();
}

bool TouchControls::ButtonHeld(int index) const {
    return std::any_of(fingers_.begin(), fingers_.end(), [index](const auto& entry) { return entry.second.button == index; });
}

void TouchControls::SetReloadState(int weapon, ReloadState state) {
    if (weapon != weapon_ || state == ReloadState::Loading || state == ReloadState::NoAmmo || state == ReloadState::NoGun) {
        reload_wait_ = 0.0f;
    }
    weapon_ = weapon;
    reload_state_ = state;
}

void TouchControls::ApplySurvivalInput(InputState& input, float dt) {
    // A quick tap can start and end between ticks. Give it one tick of hold
    // (aim uses duration), then let the weapon code handle cadence and release.
    uint32_t pressed = std::exchange(survival_pressed_, 0u);
    // Keep one tap through a draw or shove, or a shot and reload delivered in
    // the same frame. The defeat screen uses the reload bit for HUB.
    if (layout_ == Layout::Survival) {
        reload_wait_ = std::max(0.0f, reload_wait_ - dt);
        if (pressed & (kSurvivalFire | kSurvivalSwap | kSurvivalMelee)) reload_wait_ = 0.0f;
        if (pressed & kSurvivalReload) {
            const bool after_shot = (pressed & kSurvivalFire) && reload_state_ == ReloadState::Full;
            if (reload_state_ == ReloadState::Busy || after_shot) {
                reload_wait_ = after_shot ? 0.2f : 0.75f;
                pressed &= ~kSurvivalReload;
            }
#if PT_IOS && defined(PT_IOS_DIAGNOSTICS)
            LogInfo("touch: RELOAD weapon {}, state {}, queued {}", weapon_,
                    reload_state_ == ReloadState::Busy ? "BUSY" : ReloadLabel(reload_state_), reload_wait_ > 0.0f);
#endif
        }
        if (reload_wait_ > 0.0f && reload_state_ == ReloadState::Ready) {
            pressed |= kSurvivalReload;
            reload_wait_ = 0.0f;
        }
    }
    uint32_t held = pressed;
    const auto buttons = Buttons(layout_);
    for (const auto& [id, f] : fingers_) {
        if (f.role == Role::Button) held |= buttons[f.button].survival;
    }
    input.survival_pressed |= pressed;
    input.survival_held |= held;
}

void TouchControls::Publish() {
    if (!pads_) return;
    const float range = 1.2f * height_ / 10.0f;
    float lx = 0, ly = 0;
    for (const auto& [id, f] : fingers_) {
        if (f.role != Role::Move || IsMenu(layout_)) continue;
        float dx = (f.x - f.x0) / range, dy = (f.y - f.y0) / range;
        const float len = std::hypot(dx, dy);
        if (len > 1.0f) {
            dx /= len;
            dy /= len;
        }
        lx = dx;
        ly = dy;
    }
    pads_->SetAxis(slot_, "lx", lx);
    pads_->SetAxis(slot_, "ly", ly);
    pads_->SetAxis(slot_, "rx", 0.0f);
    pads_->SetAxis(slot_, "ry", 0.0f);
    const auto buttons = Buttons(layout_);
    for (int i = 0; i < static_cast<int>(buttons.size()); ++i) {
        if (buttons[i].button) pads_->SetButton(slot_, buttons[i].button, ButtonHeld(i));
    }
}

void TouchControls::Reset() {
    fingers_.clear();
    look_ = {};
    column_ = false;
    house_ = false;
    reload_wait_ = 0.0f;
    survival_pressed_ = 0;
    if (pads_) for (const char* b : {"up", "down", "left", "right"}) pads_->SetButton(slot_, b, false);
    Publish();
}

void TouchControls::SetLayout(Layout layout) {
    if (layout == layout_) return;
    Reset();  // Release the old layout's pad buttons before changing indices.
    layout_ = layout;
}

bool TouchControls::TakeColumn() {
    const bool pressed = column_;
    column_ = false;
    return pressed;
}

bool TouchControls::TakeHouse() {
    return std::exchange(house_, false);
}

glm::vec2 TouchControls::TakeLook() {
    const glm::vec2 look = look_;
    look_ = glm::vec2(0.0f);
    return look;
}

void TouchControls::Draw(ImDrawList* list, float width, float height) {
    if (!Visible() || !list || layout_ == Layout::Blocked) return;
    width_ = width;
    height_ = height;
    const float u = height / 10.0f;
    const ImU32 ring = IM_COL32(255, 255, 255, 110), fill = IM_COL32(20, 20, 20, 70), pressed = IM_COL32(170, 150, 120, 120);
    const auto buttons = Buttons(layout_);
    for (int i = 0; i < static_cast<int>(buttons.size()); ++i) {
        float cx, cy, r;
        ButtonCentre(i, cx, cy, r);
        const bool down = ButtonHeld(i);
        list->AddCircleFilled(ImVec2(cx, cy), r, down ? pressed : fill, 40);
        list->AddCircle(ImVec2(cx, cy), r, ring, 40, std::max(2.0f, u * 0.04f));
        const char* label = buttons[i].label;
        if (layout_ == Layout::Survival && buttons[i].survival == kSurvivalReload) {
            label = reload_wait_ > 0.0f ? "QUEUED" : ReloadLabel(reload_state_);
        }
        float size = r * (std::strlen(label) <= 2 ? 0.7f : buttons[i].survival ? 0.6f : 0.45f);
        ImVec2 text = ImGui::GetFont()->CalcTextSizeA(size, FLT_MAX, 0.0f, label);
        if (text.x > 1.6f * r) {
            size *= 1.6f * r / text.x;
            text = ImGui::GetFont()->CalcTextSizeA(size, FLT_MAX, 0.0f, label);
        }
        list->AddText(ImGui::GetFont(), size, ImVec2(cx - text.x / 2, cy - text.y / 2), IM_COL32(255, 255, 255, 200), label);
    }
    if (layout_ == Layout::Offer || layout_ == Layout::Retry) return;
    bool move = false, look = false;
    for (const auto& [id, f] : fingers_) {
        if (f.role == Role::Look) {
            look = true;
            list->AddCircle(ImVec2(f.x, f.y), 0.6f * u, IM_COL32(255, 255, 255, 60), 32, 2.0f);
            continue;
        }
        if (f.role != Role::Move) continue;
        move = true;
        const float range = 1.2f * u, dx = f.x - f.x0, dy = f.y - f.y0, len = std::max(range, std::hypot(dx, dy));
        list->AddCircleFilled(ImVec2(f.x0, f.y0), range, fill, 48);
        list->AddCircle(ImVec2(f.x0, f.y0), range, ring, 48, std::max(2.0f, u * 0.04f));
        list->AddCircleFilled(ImVec2(f.x0 + dx * range / len, f.y0 + dy * range / len), 0.45f * u, IM_COL32(200, 200, 200, 110), 32);
    }
    // where the sticks usually sit
    if (!move) list->AddCircle(ImVec2(2.8f * u, height - 2.8f * u), 1.2f * u, IM_COL32(255, 255, 255, 40), 48, 2.0f);
    (void)look;  // the right half has no stick: a drag turns the view
}

}  // namespace pt
