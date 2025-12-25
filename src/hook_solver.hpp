// hook_solver.hpp
#ifndef HOOK_SOLVER_HPP
#define HOOK_SOLVER_HPP

#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/rigid_body2d.hpp>
#include <godot_cpp/classes/character_body2d.hpp>

namespace godot {

class HookSolver {
public:
    // Estrutura para retornar o resultado da tensão visual e forças aplicadas
    struct SolverResult {
        float visual_tension;
        Vector2 impulse_agent;
        Vector2 impulse_dummy;
    };

    // Tradução direta de solve_distance_constraint
    static SolverResult solve(
        Node2D* agent,             // O Player
        Node2D* dummy,             // O Alvo (pode ser nullptr se for parede estática)
        Vector2 anchor_pos,        // Posição do gancho (se dummy for null)
        float target_length,
        float stiffness,
        float damping,
        float dummy_mass_scale,
        double delta               // Necessário para cálculos de frame
    );

private:
    static float get_inverse_mass(Node* node);
};

} // namespace godot

#endif // HOOK_SOLVER_HPP