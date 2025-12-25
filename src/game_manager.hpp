// game_manager.hpp
#ifndef GAME_MANAGER_HPP
#define GAME_MANAGER_HPP

#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/camera2d.hpp>
#include <godot_cpp/classes/input.hpp>
#include <godot_cpp/classes/label.hpp>
#include "player.hpp"
#include "map_system.hpp"
#include "particle_manager.hpp"
#include "weapon_system.hpp"

namespace godot {

class GameManager : public Node2D {
    GDCLASS(GameManager, Node2D)

private:
    // Referências aos sistemas
    Player* player = nullptr;
    MapSystem* map_system = nullptr;
    ParticleManager* particle_manager = nullptr;
    WeaponSystem* weapon_system = nullptr;
    Camera2D* camera = nullptr;
    
    // UI Simples (Debug/Estado)
    Label* debug_label = nullptr;

    // Estado do Jogo
    bool game_running = false;
    MapSystem::MapType current_map_mode = MapSystem::ARENA;

protected:
    static void _bind_methods();

public:
    GameManager();
    ~GameManager();

    void _ready() override;
    void _process(double delta) override;
    void _input(const Ref<InputEvent>& event) override;

    // Funções de Controle
    void start_game(MapSystem::MapType mode);
    void reset_game();
};

} // namespace godot

#endif // GAME_MANAGER_HPP