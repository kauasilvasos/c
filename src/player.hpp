// player.hpp
#ifndef PLAYER_HPP
#define PLAYER_HPP

#include <godot_cpp/classes/character_body2d.hpp>
#include <godot_cpp/classes/input.hpp>
#include <godot_cpp/classes/line2d.hpp>
#include <godot_cpp/classes/camera2d.hpp>
#include <godot_cpp/classes/physics_direct_space_state2d.hpp>
#include <godot_cpp/classes/rigid_body2d.hpp>
#include <godot_cpp/variant/vector2.hpp>

namespace godot {

class Player : public CharacterBody2D {
    GDCLASS(Player, CharacterBody2D)

public:
    // Estados do Gancho
    enum HookState {
        IDLE = 0,
        FLYING = 1,
        ATTACHED = 2
    };

    // As "3 Marchas"
    enum HookGear {
        GEAR_WEAK = 1,   // Ajuste fino / Slack
        GEAR_NEUTRAL = 2,// Pêndulo / Puxão médio
        GEAR_STRONG = 3  // Escalada agressiva
    };

private:
    // Referências a nós filhos (Visuals)
    Line2D* rope_visual = nullptr;
    Camera2D* camera = nullptr;

    // Configurações (Config.py traduzido para C++)
    const float GRAVITY = 980.0f; // Ajustado para escala do Godot (pixels/s^2)
    const float MOVE_SPEED = 300.0f;
    const float JUMP_FORCE = -400.0f;
    const float HOOK_SPEED = 1500.0f;
    const float HOOK_RANGE = 400.0f;
    
    // Variáveis de Física do Player
    int current_gear = GEAR_NEUTRAL;
    HookState hook_state = IDLE;
    Vector2 hook_pos;          // Posição da ponta do gancho no mundo
    Vector2 hook_vel;          // Velocidade do projétil do gancho
    float rope_length = 0.0f;  // Comprimento alvo da corda
    float hook_active_time = 0.0f;

    // Alvo dinâmico (se acertar um inimigo/dummy)
    RigidBody2D* hooked_body = nullptr;
    Vector2 hooked_body_offset; // Offset local do ponto de impacto no corpo

    // Camera Trauma
    float trauma = 0.0f;
    float trauma_decay = 0.8f; // Por segundo

protected:
    static void _bind_methods();

public:
    Player();
    ~Player();

    void _ready() override;
    void _physics_process(double delta) override;
    void _input(const Ref<InputEvent>& event) override;

private:
    // Métodos Internos
    void update_movement(double delta);
    void update_hook(double delta);
    void solve_hook_physics(double delta);
    void update_visuals();
    void apply_camera_shake(double delta);
    
    // Auxiliar para a física do gancho
    float get_inverse_mass(Node* node);
};

} // namespace godot

#endif // PLAYER_HPP