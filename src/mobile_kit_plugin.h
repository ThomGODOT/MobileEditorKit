#pragma once

#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/editor_plugin.hpp>
#include <godot_cpp/classes/global_constants.hpp>
#include <godot_cpp/classes/v_box_container.hpp>
#include <godot_cpp/templates/vector.hpp>

#include "mobile_touch_3d_controller.h"

namespace godot {

class MobileKitPlugin : public EditorPlugin {
    GDCLASS(MobileKitPlugin, EditorPlugin)

private:
    MobileTouch3DController *controller = nullptr;
    VBoxContainer *hud_root = nullptr;
    Button *mode_btn = nullptr;
    Button *sticks_btn = nullptr;

    Vector<Control *> cached_builtin_sticks;
    bool builtin_sticks_hidden = false;

    void _find_and_toggle_builtin_sticks(bool p_hide);
    void _on_mode_pressed();
    void _on_sticks_pressed();
    void _on_shortcut_pressed(int32_t p_key, bool p_shift, bool p_ctrl);

protected:
    static void _bind_methods();

public:
    void _enter_tree() override;
    void _exit_tree() override;
};

} // namespace godot
