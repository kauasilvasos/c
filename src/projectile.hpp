// projectile.hpp
#ifndef PROJECTILE_HPP
#define PROJECTILE_HPP

#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/physics_direct_space_state2d.hpp>
#include "particle_manager.hpp"

namespace godot {

class Projectile : public Node2D {
    GDCLASS(Projectile, Node2D)

private:
    Vector2 velocity;
    float lifetime;
    bool active = true;
    ParticleManager* particle_manager_ref = nullptr; // Referência para emitir partículas

    // Configurações
    const float GRAVITY = 0.5f * 60.0f * 60.0f; // Ajustado para pixels/s² no Godot
    const float BLAST_RADIUS = 120.0f;
    const float BLAST_FORCE = 10.0f * 50.0f; // Ajuste de escala
    const float GRENADE_SIZE = 12.0f;

protected:
    static void _bind_methods();

public:
    Projectile();
    ~Projectile();

    void launch(Vector2 start_pos, Vector2 direction, float speed, float duration_frames, ParticleManager* pm);
    void _physics_process(double delta) override;
    void _draw() override;

private:
    void explode();
    void apply_blast_impulse(Node* node, Vector2 blast_center);
};

} // namespace godot

#endif // PROJECTILE_HPP