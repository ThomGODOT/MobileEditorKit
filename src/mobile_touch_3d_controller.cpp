#include "mobile_touch_3d_controller.h"

#include <godot_cpp/classes/input.hpp>
#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/input_event_mouse_motion.hpp>
#include <godot_cpp/classes/input_event_screen_drag.hpp>
#include <godot_cpp/classes/input_event_screen_touch.hpp>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/classes/window.hpp>
#include <godot_cpp/core/math.hpp>

using namespace godot;

void MobileTouch3DController::_bind_methods() {
}

void MobileTouch3DController::setup(SubViewport *p_viewport) {
    target_viewport = p_viewport;
}

void MobileTouch3DController::_enter_tree() {
    set_anchors_preset(PRESET_FULL_RECT);
    set_mouse_filter(MOUSE_FILTER_IGNORE);
    set_process_input(true);
}

void MobileTouch3DController::set_nav_mode(NavMode p_mode) {
    _release_active_mouse_drag();
    active_touches.clear();
    one_finger_dragging = false;
    two_finger_active = false;
    nav_mode = p_mode;
    haptic_tick(16);
}

void MobileTouch3DController::haptic_tick(int32_t p_ms) {
    Input::get_singleton()->vibrate_handheld(p_ms);
}

bool MobileTouch3DController::_point_in_viewport(const Vector2 &p_global_pos) const {
    if (!is_visible_in_tree()) {
        return false;
    }
    return get_global_rect().has_point(p_global_pos);
}

void MobileTouch3DController::_push_synthetic(const Ref<InputEvent> &p_ev) {
    Window *win = get_window();
    if (!win || p_ev.is_null()) {
        return;
    }
    is_emitting_synthetic = true;
    win->push_input(p_ev, false);
    is_emitting_synthetic = false;
}

void MobileTouch3DController::_emit_mouse_button(MouseButton p_button, bool p_pressed, const Vector2 &p_pos, bool p_shift, bool p_ctrl) {
    Ref<InputEventMouseButton> ev;
    ev.instantiate();
    ev->set_button_index(p_button);
    ev->set_pressed(p_pressed);
    ev->set_position(p_pos);
    ev->set_global_position(p_pos);
    ev->set_shift_pressed(p_shift);
    ev->set_ctrl_pressed(p_ctrl);
    if (p_pressed) {
        if (p_button == MOUSE_BUTTON_MIDDLE) {
            ev->set_button_mask(MOUSE_BUTTON_MASK_MIDDLE);
        } else if (p_button == MOUSE_BUTTON_LEFT) {
            ev->set_button_mask(MOUSE_BUTTON_MASK_LEFT);
        }
    }
    _push_synthetic(ev);
}

void MobileTouch3DController::_emit_mouse_motion(const Vector2 &p_pos, const Vector2 &p_rel, BitField<MouseButtonMask> p_button_mask, bool p_shift, bool p_ctrl) {
    Ref<InputEventMouseMotion> ev;
    ev.instantiate();
    ev->set_position(p_pos);
    ev->set_global_position(p_pos);
    ev->set_relative(p_rel);
    ev->set_button_mask(p_button_mask);
    ev->set_shift_pressed(p_shift);
    ev->set_ctrl_pressed(p_ctrl);
    _push_synthetic(ev);
}

void MobileTouch3DController::send_shortcut_key(Key p_keycode, bool p_shift, bool p_ctrl) {
    Ref<InputEventKey> down;
    down.instantiate();
    down->set_keycode(p_keycode);
    down->set_physical_keycode(p_keycode);
    down->set_pressed(true);
    down->set_shift_pressed(p_shift);
    down->set_ctrl_pressed(p_ctrl);
    _push_synthetic(down);

    Ref<InputEventKey> up;
    up.instantiate();
    up->set_keycode(p_keycode);
    up->set_physical_keycode(p_keycode);
    up->set_pressed(false);
    up->set_shift_pressed(p_shift);
    up->set_ctrl_pressed(p_ctrl);
    _push_synthetic(up);

    haptic_tick(12);
}

void MobileTouch3DController::_release_active_mouse_drag() {
    if (mmb_active) {
        _emit_mouse_button(MOUSE_BUTTON_MIDDLE, false, last_single_pos);
        mmb_active = false;
    }
    if (pan_zoom_mmb_active) {
        _emit_mouse_button(MOUSE_BUTTON_MIDDLE, false, virtual_mouse_pos);
        pan_zoom_mmb_active = false;
    }
}

void MobileTouch3DController::_input(const Ref<InputEvent> &p_event) {
    if (is_emitting_synthetic || !is_visible_in_tree()) {
        return;
    }

    Viewport *vp = get_viewport();
    if (!vp) {
        return;
    }

    Ref<InputEventScreenTouch> touch = p_event;
    Ref<InputEventScreenDrag> drag = p_event;
    Ref<InputEventMouseButton> mouse_btn = p_event;
    Ref<InputEventMouseMotion> mouse_mot = p_event;

    if (mouse_btn.is_valid() || mouse_mot.is_valid()) {
        Vector2 mpos = mouse_btn.is_valid() ? mouse_btn->get_position() : mouse_mot->get_position();
        if (_point_in_viewport(mpos)) {
            if (nav_mode == NAV_ORBIT || active_touches.size() >= 2 || two_finger_active) {
                vp->set_input_as_handled();
            }
        }
        return;
    }

    if (touch.is_valid()) {
        int idx = touch->get_index();
        Vector2 pos = touch->get_position();

        if (touch->is_pressed()) {
            if (!_point_in_viewport(pos)) {
                return;
            }

            active_touches[idx] = pos;

            if (active_touches.size() == 1) {
                one_finger_start = pos;
                last_single_pos = pos;
                one_finger_dragging = false;

                if (nav_mode == NAV_ORBIT) {
                    vp->set_input_as_handled();
                }
            } else if (active_touches.size() == 2) {
                _release_active_mouse_drag();
                one_finger_dragging = false;
                two_finger_active = true;

                Vector2 pts[2];
                int i = 0;
                for (const KeyValue<int, Vector2> &kv : active_touches) {
                    if (i < 2) pts[i++] = kv.value;
                }
                prev_centroid = (pts[0] + pts[1]) * 0.5f;
                prev_pinch_dist = pts[0].distance_to(pts[1]);
                virtual_mouse_pos = prev_centroid;

                vp->set_input_as_handled();
            } else {
                vp->set_input_as_handled();
            }
        } else {
            if (!active_touches.has(idx)) {
                return;
            }
            active_touches.erase(idx);

            if (two_finger_active && active_touches.size() < 2) {
                _release_active_mouse_drag();
                two_finger_active = false;
                if (active_touches.size() == 1) {
                    for (const KeyValue<int, Vector2> &kv : active_touches) {
                        one_finger_start = kv.value;
                        last_single_pos = kv.value;
                        one_finger_dragging = false;
                    }
                }
                vp->set_input_as_handled();
                return;
            }

            if (nav_mode == NAV_ORBIT && active_touches.is_empty()) {
                if (one_finger_dragging) {
                    _release_active_mouse_drag();
                } else {
                    _emit_mouse_button(MOUSE_BUTTON_LEFT, true, pos);
                    _emit_mouse_button(MOUSE_BUTTON_LEFT, false, pos);

                    uint64_t now = Time::get_singleton()->get_ticks_msec();
                    if ((now - last_tap_time_ms) <= DOUBLE_TAP_MS && pos.distance_to(last_tap_pos) <= DOUBLE_TAP_DIST_PX) {
                        send_shortcut_key(KEY_F);
                        last_tap_time_ms = 0;
                    } else {
                        last_tap_time_ms = now;
                        last_tap_pos = pos;
                    }
                }
                one_finger_dragging = false;
                vp->set_input_as_handled();
            }
        }
        return;
    }

    if (drag.is_valid()) {
        int idx = drag->get_index();
        if (!active_touches.has(idx)) {
            return;
        }
        Vector2 pos = drag->get_position();
        active_touches[idx] = pos;

        if (active_touches.size() >= 2) {
            Vector2 pts[2];
            int i = 0;
            for (const KeyValue<int, Vector2> &kv : active_touches) {
                if (i < 2) pts[i++] = kv.value;
            }
            Vector2 centroid = (pts[0] + pts[1]) * 0.5f;
            float dist = pts[0].distance_to(pts[1]);

            Vector2 pan_delta = centroid - prev_centroid;
            float pinch_delta = dist - prev_pinch_dist;

            if (!pan_zoom_mmb_active) {
                virtual_mouse_pos = centroid;
                _emit_mouse_button(MOUSE_BUTTON_MIDDLE, true, virtual_mouse_pos, true, false);
                pan_zoom_mmb_active = true;
            }

            if (Math::abs(pinch_delta) > pan_delta.length() * 0.75f && Math::abs(pinch_delta) > 0.5f) {
                Vector2 zoom_rel(0.0f, -pinch_delta * 1.35f);
                virtual_mouse_pos += zoom_rel;
                _emit_mouse_motion(virtual_mouse_pos, zoom_rel, MOUSE_BUTTON_MASK_MIDDLE, false, true);
            } else if (pan_delta.length_squared() > 0.01f) {
                virtual_mouse_pos += pan_delta;
                _emit_mouse_motion(virtual_mouse_pos, pan_delta, MOUSE_BUTTON_MASK_MIDDLE, true, false);
            }

            prev_centroid = centroid;
            prev_pinch_dist = dist;
            vp->set_input_as_handled();
            return;
        }

        if (nav_mode == NAV_ORBIT && active_touches.size() == 1) {
            if (!one_finger_dragging && pos.distance_to(one_finger_start) > DRAG_THRESHOLD_PX) {
                one_finger_dragging = true;
                _emit_mouse_button(MOUSE_BUTTON_MIDDLE, true, one_finger_start);
                mmb_active = true;
                last_single_pos = one_finger_start;
            }

            if (one_finger_dragging) {
                Vector2 rel = pos - last_single_pos;
                _emit_mouse_motion(pos, rel, MOUSE_BUTTON_MASK_MIDDLE);
                last_single_pos = pos;
            }
            vp->set_input_as_handled();
        }
    }
}
