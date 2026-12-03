#include "register_types.h"
#include "mobile_touch_3d_controller.h"
#include "mobile_kit_plugin.h"

#include <gdextension_interface.h>
#include <godot_cpp/core/defs.hpp>
#include <godot_cpp/godot.hpp>
#include <godot_cpp/classes/editor_plugin_registration.hpp>

using namespace godot;

void initialize_mobile_editor_kit(ModuleInitializationLevel p_level) {
    if (p_level == MODULE_INITIALIZATION_LEVEL_EDITOR) {
        GDREGISTER_CLASS(MobileTouch3DController);
        GDREGISTER_CLASS(MobileKitPlugin);
        EditorPlugins::add_by_type<MobileKitPlugin>();
    }
}

void uninitialize_mobile_editor_kit(ModuleInitializationLevel p_level) {
    if (p_level == MODULE_INITIALIZATION_LEVEL_EDITOR) {
        EditorPlugins::remove_by_type<MobileKitPlugin>();
    }
}

extern "C" {
GDExtensionBool GDE_EXPORT mobile_editor_kit_init(
    GDExtensionInterfaceGetProcAddress p_get_proc_address,
    const GDExtensionClassLibraryPtr p_library,
    GDExtensionInitialization *r_initialization
) {
    GDExtensionBinding::InitObject init_obj(p_get_proc_address, p_library, r_initialization);
    init_obj.register_initializer(initialize_mobile_editor_kit);
    init_obj.register_terminator(uninitialize_mobile_editor_kit);
    init_obj.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_EDITOR);
    return init_obj.init();
}
}
