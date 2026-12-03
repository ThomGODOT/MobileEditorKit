#pragma once

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/global_constants.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/sub_viewport.hpp>
#include <godot_cpp/templates/hash_map.hpp>

namespace godot {

class MobileTouch3DController : public Control {
    GDCLASS(MobileTouch3DController, Control)

public:
    enum NavMode {
        NAV_ORBIT = 0,
        NAV_GIZMO = 1,
    };

private:
    SubViewport *target_viewport = nullptr;
    NavMode nav_mode = NAV_ORBIT;

    HashMap<int, Vector2> active_touches;
    bool is_emitting_synthetic = false;

    bool one_finger_dragging = false;
    bool mmb_active = false;
    Vector2 one_finger_start;
    Vector2 last_single_pos;
    uint64_t last_tap_time_ms = 0;
    Vector2 last_tap_pos;

    bool two_finger_active = false;
    bool pan_zoom_mmb_active = false;
    Vector2 prev_centroid;
    float prev_pinch_dist = 0.0f;
    Vector2 virtual_mouse_pos;

    static constexpr float DRAG_THRESHOLD_PX = 10.0f;
    static constexpr uint64_t DOUBLE_TAP_MS = 320;
    static constexpr float DOUBLE_TAP_DIST_PX = 36.0f;

    bool _point_in_viewport(const Vector2 &p_global_pos) const;
    void _release_active_mouse_drag();

    void _emit_mouse_button(MouseButton p_button, bool p_pressed, const Vector2 &p_pos, bool p_shift = false, bool p_ctrl = false);
    void _emit_mouse_motion(const Vector2 &p_pos, const Vector2 &p_rel, BitField<MouseButtonMask> p_button_mask, bool p_shift = false, bool p_ctrl = false);
    void _push_synthetic(const Ref<InputEvent> &p_ev);

protected:
    static void _bind_methods();

public:
    void setup(SubViewport *p_viewport);
    void set_nav_mode(NavMode p_mode);
    NavMode get_nav_mode() const { return nav_mode; }

    void send_shortcut_key(Key p_keycode, bool p_shift = false, bool p_ctrl = false);
    void haptic_tick(int32_t p_ms = 14);

    void _enter_tree() override;
    void _input(const Ref<InputEvent> &p_event) override;
};

} // namespace godot
