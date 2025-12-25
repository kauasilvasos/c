// src/weapon_system.hpp
#ifndef WEAPON_SYSTEM_HPP
#define WEAPON_SYSTEM_HPP

#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/line2d.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/color.hpp>

namespace godot {

class WeaponSystem : public Node2D {
    GDCLASS(WeaponSystem, Node2D)

public:
    // Configurações
    const int RIFLE_MAX_BOUNCES = 3;
    const float RIFLE_RANGE = 800.0f;
    const float RIFLE_FORCE = 15.0f * 50.0f;
    const float GRENADE_SPEED = 18.0f * 40.0f;
    
    // Referência visual
    Line2D* laser_trail_visual = nullptr;

protected:
    static void _bind_methods();

public:
    WeaponSystem();
    ~WeaponSystem();

    void fire_rifle(Vector2 start_pos, Vector2 direction, Node2D* owner_player);
    void apply_damage_impulse(Node* node, Vector2 impulse);
    void spawn_particles(Vector2 pos, Color color);
};

} // namespace godot

#endif // WEAPON_SYSTEM_HPP