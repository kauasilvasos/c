// hook_solver.cpp
#include "hook_solver.hpp"
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/classes/physics_server2d.hpp>

using namespace godot;

float HookSolver::get_inverse_mass(Node* node) {
    // Lógica de massa inversa
    if (!node) return 0.0f; // Estático

    RigidBody2D* rb = Object::cast_to<RigidBody2D>(node);
    if (rb) {
        float mass = rb->get_mass();
        return (mass > 0) ? (1.0f / mass) : 0.0f;
    }
    
    // CharacterBody2D (Player) geralmente tem massa "infinita" na física padrão,
    // mas para o gancho assumimos massa 1.0 para ele ser puxado.
    if (Object::cast_to<CharacterBody2D>(node)) return 1.0f;

    return 0.0f;
}

HookSolver::SolverResult HookSolver::solve(Node2D* agent, Node2D* dummy, Vector2 anchor_pos, 
                                           float target_length, float stiffness, float damping, 
                                           float dummy_mass_scale, double delta) {
    SolverResult result = {0.0f, Vector2(), Vector2()};

    Vector2 p1 = agent->get_global_position();
    Vector2 p2 = dummy ? dummy->get_global_position() : anchor_pos;

    Vector2 delta_pos = p2 - p1;
    float current_dist = delta_pos.length();

    // if current_distance < 0.001 or ... return 0.0
    if (current_dist < 0.001f || current_dist <= target_length) {
        return result;
    }

    Vector2 normal = delta_pos / current_dist;
    float error = current_dist - target_length;

    float w_agent = get_inverse_mass(agent); // Geralmente 1.0
    float w_dummy = get_inverse_mass(dummy); // 0.0 se parede, >0 se RigidBody

    // Aplica escala de massa do Dummy (ex: neutro puxa player)
    if (dummy_mass_scale != 1.0f && w_dummy > 0.0f) {
        w_dummy /= dummy_mass_scale;
    }

    // High Ground Advantage
    // Se agente (p1) está ACIMA (y menor) do dummy (p2)
    if (dummy && p1.y < p2.y) {
        w_dummy *= 2.5f; // Dummy fica "mais leve"
    }

    float w_total = w_agent + w_dummy;
    if (w_total <= 0.00001f) return result;

    // Cálculo da correção
    float correction_mag = (error / w_total) * stiffness;
    
    // Convertemos a correção de posição (Verlet) para Impulso/Velocidade para o Godot
    // Python usava: pos += move. Godot usa: velocity += impulse
    // Multiplicamos por um fator (ex: 60.0) para compensar a lógica baseada em frames do Python
    float velocity_compensation = 60.0f; 

    Vector2 move_agent = normal * (correction_mag * w_agent);
    Vector2 move_dummy = -normal * (correction_mag * w_dummy);

    result.impulse_agent = move_agent * velocity_compensation;
    result.impulse_dummy = move_dummy * velocity_compensation;

    // Damping (Amortecimento)
    // Precisamos das velocidades relativas
    Vector2 v1 = (Object::cast_to<CharacterBody2D>(agent)) ? Object::cast_to<CharacterBody2D>(agent)->get_velocity() : Vector2();
    Vector2 v2 = Vector2();
    if (dummy) {
        if (RigidBody2D* rb = Object::cast_to<RigidBody2D>(dummy)) v2 = rb->get_linear_velocity();
    }

    Vector2 rel_vel = v2 - v1;
    float vel_along_normal = rel_vel.dot(normal);

    if (vel_along_normal > 0) {
        float j = -vel_along_normal * damping;
        float impulse_mag = j / w_total;
        
        result.impulse_agent -= normal * (impulse_mag * w_agent);
        result.impulse_dummy += normal * (impulse_mag * w_dummy);
    }

    // visual_tension = min(1.0, error / 50.0)
    result.visual_tension = Math::min(1.0f, error / 50.0f);

    return result;
}