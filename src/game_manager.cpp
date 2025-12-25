// src/game_manager.cpp
#include "game_manager.hpp"
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

void GameManager::_bind_methods() {
    // Expor se necessário
}

GameManager::GameManager() {}
GameManager::~GameManager() {}

void GameManager::_ready() {
    particle_manager = memnew(ParticleManager);
    add_child(particle_manager);

    weapon_system = memnew(WeaponSystem);
    add_child(weapon_system);

    map_system = memnew(MapSystem);
    add_child(map_system);

    debug_label = memnew(Label);
    debug_label->set_position(Vector2(20, 20));
    add_child(debug_label);

    // Usa int direto (MapSystem::ARENA == 0)
    start_game(MapSystem::ARENA); 
}

// ALTERADO: Recebe int
void GameManager::start_game(int mode) {
    current_map_mode = mode;
    
    // Passa int direto, reset_map já espera int agora
    map_system->reset_map(mode);

    if (player) {
        player->queue_free();
    }

    player = memnew(Player);
    
    float spawn_x = 1280.0f / 2.0f;
    float spawn_y = 720.0f - 300.0f;
    
    if (mode == MapSystem::INFINITE) {
        spawn_y = 720.0f - 100.0f; 
    }

    player->set_position(Vector2(spawn_x, spawn_y));
    player->set_particle_manager(particle_manager);
    player->set_weapon_system(weapon_system);
    
    add_child(player);

    if (!camera) {
        camera = memnew(Camera2D);
        add_child(camera);
    }
    
    camera->set_position_smoothing_enabled(true);
    camera->set_position_smoothing_speed(5.0f);
}

void GameManager::_process(double delta) {
    if (player) {
        camera->set_global_position(player->get_global_position());

        if (current_map_mode == MapSystem::INFINITE) {
            map_system->update_map(player->get_global_position());
        }

        debug_label->set_text("FPS: " + String::num(Engine::get_singleton()->get_frames_per_second()) + 
                            "\nGear: " + String::num(player->get_current_gear()));
    }
}

void GameManager::_input(const Ref<InputEvent>& event) {
    if (event->is_action_pressed("toggle_map")) { 
        int new_mode = (current_map_mode == MapSystem::ARENA) ? MapSystem::INFINITE : MapSystem::ARENA;
        start_game(new_mode);
    }
}

void GameManager::reset_game() {
    start_game(current_map_mode);
}