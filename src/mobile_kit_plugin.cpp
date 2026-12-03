#include "mobile_kit_plugin.h"

#include <godot_cpp/classes/box_container.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/editor_interface.hpp>
#include <godot_cpp/classes/h_box_container.hpp>
#include <godot_cpp/classes/sub_viewport.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/typed_array.hpp>

using namespace godot;

void MobileKitPlugin::_bind_methods() {
}

static Button *_make_pill(const String &p_text, int p_min_w = 56, int p_min_h = 44) {
    Button *b = memnew(Button);
    b->set_text(p_text);
    b->set_custom_minimum_size(Vector2((float)p_min_w, (float)p_min_h));
    b->set_focus_mode(Control::FOCUS_NONE);
    return b;
}

void MobileKitPlugin::_enter_tree() {
    EditorInterface *ei = EditorInterface::get_singleton();
    if (!ei) return;

    SubViewport *vp3d = ei->get_editor_viewport_3d(0);
    if (!vp3d) return;

    Control *vp_container = Object::cast_to<Control>(vp3d->get_parent());
    if (!vp_container) return;

    controller = memnew(MobileTouch3DController);
    controller->setup(vp3d);
    vp_container->add_child(controller);

    hud_root = memnew(VBoxContainer);
    hud_root->set_anchors_preset(Control::PRESET_TOP_RIGHT);
    hud_root->set_offset(SIDE_LEFT, -220);
    hud_root->set_offset(SIDE_TOP, 52);
    hud_root->set_offset(SIDE_RIGHT, -12);
    hud_root->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
    controller->add_child(hud_root);

    HBoxContainer *row1 = memnew(HBoxContainer);
    row1->set_alignment(BoxContainer::ALIGNMENT_END);
    hud_root->add_child(row1);

    mode_btn = _make_pill("Orbit", 86, 46);
    mode_btn->connect("pressed", callable_mp(this, &MobileKitPlugin::_on_mode_pressed));
    row1->add_child(mode_btn);

    sticks_btn = _make_pill("Hide Sticks", 96, 46);
    sticks_btn->connect("pressed", callable_mp(this, &MobileKitPlugin::_on_sticks_pressed));
    row1->add_child(sticks_btn);

    HBoxContainer *row2 = memnew(HBoxContainer);
    row2->set_alignment(BoxContainer::ALIGNMENT_END);
    hud_root->add_child(row2);

    Button *top_btn = _make_pill("Top");
    top_btn->connect("pressed", callable_mp(this, &MobileKitPlugin::_on_shortcut_pressed).bind((int32_t)KEY_KP_7, false, false));
    row2->add_child(top_btn);

    Button *front_btn = _make_pill("Front");
    front_btn->connect("pressed", callable_mp(this, &MobileKitPlugin::_on_shortcut_pressed).bind((int32_t)KEY_KP_1, false, false));
    row2->add_child(front_btn);

    Button *right_btn = _make_pill("Right");
    right_btn->connect("pressed", callable_mp(this, &MobileKitPlugin::_on_shortcut_pressed).bind((int32_t)KEY_KP_3, false, false));
    row2->add_child(right_btn);

    Button *ortho_btn = _make_pill("Ortho");
    ortho_btn->connect("pressed", callable_mp(this, &MobileKitPlugin::_on_shortcut_pressed).bind((int32_t)KEY_KP_5, false, false));
    row2->add_child(ortho_btn);

    HBoxContainer *row3 = memnew(HBoxContainer);
    row3->set_alignment(BoxContainer::ALIGNMENT_END);
    hud_root->add_child(row3);

    Button *focus_btn = _make_pill("Focus", 64);
    focus_btn->connect("pressed", callable_mp(this, &MobileKitPlugin::_on_shortcut_pressed).bind((int32_t)KEY_F, false, false));
    row3->add_child(focus_btn);

    Button *move_btn = _make_pill("W", 44);
    move_btn->connect("pressed", callable_mp(this, &MobileKitPlugin::_on_shortcut_pressed).bind((int32_t)KEY_W, false, false));
    row3->add_child(move_btn);

    Button *rot_btn = _make_pill("E", 44);
    rot_btn->connect("pressed", callable_mp(this, &MobileKitPlugin::_on_shortcut_pressed).bind((int32_t)KEY_E, false, false));
    row3->add_child(rot_btn);

    Button *scale_btn = _make_pill("R", 44);
    scale_btn->connect("pressed", callable_mp(this, &MobileKitPlugin::_on_shortcut_pressed).bind((int32_t)KEY_R, false, false));
    row3->add_child(scale_btn);

    Button *undo_btn = _make_pill("Undo", 62);
    undo_btn->connect("pressed", callable_mp(this, &MobileKitPlugin::_on_shortcut_pressed).bind((int32_t)KEY_Z, false, true));
    row3->add_child(undo_btn);
}

void MobileKitPlugin::_exit_tree() {
    if (builtin_sticks_hidden) {
        _find_and_toggle_builtin_sticks(false);
    }
    if (controller) {
        controller->queue_free();
        controller = nullptr;
        hud_root = nullptr;
    }
}

void MobileKitPlugin::_on_mode_pressed() {
    if (!controller || !mode_btn) return;
    if (controller->get_nav_mode() == MobileTouch3DController::NAV_ORBIT) {
        controller->set_nav_mode(MobileTouch3DController::NAV_GIZMO);
        mode_btn->set_text("Gizmo");
    } else {
        controller->set_nav_mode(MobileTouch3DController::NAV_ORBIT);
        mode_btn->set_text("Orbit");
    }
}

void MobileKitPlugin::_on_sticks_pressed() {
    builtin_sticks_hidden = !builtin_sticks_hidden;
    _find_and_toggle_builtin_sticks(builtin_sticks_hidden);
    if (sticks_btn) {
        sticks_btn->set_text(builtin_sticks_hidden ? "Show Sticks" : "Hide Sticks");
    }
    if (controller) controller->haptic_tick(14);
}

void MobileKitPlugin::_on_shortcut_pressed(int32_t p_key, bool p_shift, bool p_ctrl) {
    if (controller) {
        controller->send_shortcut_key((Key)p_key, p_shift, p_ctrl);
    }
}

void MobileKitPlugin::_find_and_toggle_builtin_sticks(bool p_hide) {
    if (p_hide) {
        cached_builtin_sticks.clear();
        EditorInterface *ei = EditorInterface::get_singleton();
        if (!ei) return;
        SubViewport *vp3d = ei->get_editor_viewport_3d(0);
        if (!vp3d || !vp3d->get_parent()) return;

        Node *node3d_vp = vp3d->get_parent()->get_parent();
        if (!node3d_vp) return;

        TypedArray<Node> children = node3d_vp->get_children();
        for (int i = 0; i < children.size(); i++) {
            Control *c = Object::cast_to<Control>(children[i]);
            if (!c || !c->is_visible()) continue;
            if (c->get_class() == "Control" && c->get_child_count() == 0) {
                Size2 sz = c->get_size();
                if (sz.x >= 80.0f && sz.x <= 400.0f && Math::abs(sz.x - sz.y) < 10.0f) {
                    c->hide();
                    cached_builtin_sticks.push_back(c);
                }
            }
        }
    } else {
        for (int i = 0; i < cached_builtin_sticks.size(); i++) {
            if (cached_builtin_sticks[i]) {
                cached_builtin_sticks[i]->show();
            }
        }
        cached_builtin_sticks.clear();
    }
}
