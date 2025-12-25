// register_types.cpp
#include "register_types.h"

#include <gdextension_interface.h>
#include <godot_cpp/core/defs.hpp>
#include <godot_cpp/godot.hpp>

// Inclua seus headers
#include "player.hpp"
#include "map_system.hpp"
#include "particle_manager.hpp"
#include "weapon_system.hpp"
#include "projectile.hpp"
#include "game_manager.hpp"

using namespace godot;

void initialize_example_module(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
        return;
    }

    // Registra as classes na Engine
    ClassDB::register_class<Player>();
    ClassDB::register_class<MapSystem>();
    ClassDB::register_class<ParticleManager>();
    ClassDB::register_class<WeaponSystem>();
    ClassDB::register_class<Projectile>();
    ClassDB::register_class<GameManager>();
}

void uninitialize_example_module(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
        return;
    }
}

extern "C" {
// Inicialização da biblioteca
GDExtensionBool GDE_EXPORT example_library_init(GDExtensionInterfaceGetProcAddress p_get_proc_address, const GDExtensionClassLibraryPtr p_library, GDExtensionInitialization *r_initialization) {
    godot::GDExtensionBinding::InitObject init_obj(p_get_proc_address, p_library, r_initialization);

    init_obj.register_initializer(initialize_example_module);
    init_obj.register_terminator(uninitialize_example_module);
    init_obj.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);

    return init_obj.init();
}
}