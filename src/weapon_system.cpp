// src/weapon_system.cpp
#include "weapon_system.hpp"

// --- INCLUDES OBRIGATÓRIOS PARA CORRIGIR O ERRO ---
#include <godot_cpp/classes/world_2d.hpp>              // Corrige: invalid use of incomplete type 'class godot::World2D'
#include <godot_cpp/classes/physics_direct_space_state2d.hpp>
#include <godot_cpp/classes/physics_ray_query_parameters2d.hpp>
#include <godot_cpp/classes/collision_object2d.hpp>    // Corrige: 'CollisionObject2D' was not declared
#include <godot_cpp/classes/rigid_body2d.hpp>          // Corrige: 'RigidBody2D' was not declared
#include <godot_cpp/classes/character_body2d.hpp>      // Corrige: 'CharacterBody2D' was not declared
#include <godot_cpp/classes/engine.hpp>
// ---------------------------------------------------

using namespace godot;

void WeaponSystem::_bind_methods() {
    // Bindings vazios por enquanto
}

WeaponSystem::WeaponSystem() {
}

WeaponSystem::~WeaponSystem() {
}

void WeaponSystem::fire_rifle(Vector2 start_pos, Vector2 direction, Node2D* owner_player) {
    // PhysicsDirectSpaceState2D* space_state = get_world_2d()->get_direct_space_state();
    // Agora o compilador sabe o que é World2D graças ao include acima
    PhysicsDirectSpaceState2D* space_state = get_world_2d()->get_direct_space_state();
    
    Vector2 current_start = start_pos;
    Vector2 current_dir = direction.normalized();
    float remaining_range = RIFLE_RANGE;
    
    // Configura visual
    if (!laser_trail_visual) {
        // Se não tiver visual instanciado, tenta buscar ou criar (segurança)
        laser_trail_visual = memnew(Line2D);
        add_child(laser_trail_visual);
    }

    if (laser_trail_visual) {
        laser_trail_visual->clear_points();
        laser_trail_visual->add_point(current_start);
        laser_trail_visual->set_visible(true);
        laser_trail_visual->set_default_color(Color(0.7, 0.2, 1.0, 1.5));
        laser_trail_visual->set_width(3.0);
    }

    TypedArray<RID> exclude;
    // if (Object::cast_to<CollisionObject2D>(owner_player))
    // Agora o compilador sabe o que é CollisionObject2D
    CollisionObject2D* owner_col = Object::cast_to<CollisionObject2D>(owner_player);
    if (owner_col) {
        exclude.append(owner_col->get_rid());
    }

    for (int i = 0; i <= RIFLE_MAX_BOUNCES; ++i) {
        Vector2 end_pos = current_start + (current_dir * remaining_range);
        
        Ref<PhysicsRayQueryParameters2D> query = PhysicsRayQueryParameters2D::create(current_start, end_pos);
        query->set_exclude(exclude);
        
        Dictionary result = space_state->intersect_ray(query);

        if (result.is_empty()) {
            if (laser_trail_visual) laser_trail_visual->add_point(end_pos);
            break;
        }

        Vector2 hit_point = result["position"];
        Vector2 normal = result["normal"];
        Node* collider = Object::cast_to<Node>(result["collider"]);

        if (laser_trail_visual) laser_trail_visual->add_point(hit_point);

        if (collider) {
             // collider->is_class("RigidBody2D")
             // É mais performático usar cast direto do que string check em loop crítico
             if (Object::cast_to<RigidBody2D>(collider) || Object::cast_to<CharacterBody2D>(collider)) {
                apply_damage_impulse(collider, current_dir * RIFLE_FORCE);
                spawn_particles(hit_point, Color(0.7, 0.2, 1.0));
                break; 
             }
        }

        // Rebate
        current_dir = current_dir.bounce(normal);
        
        float dist_traveled = current_start.distance_to(hit_point);
        remaining_range -= dist_traveled;
        current_start = hit_point + (normal * 1.5f); // Offset levemente maior para evitar colisão imediata
        
        if (remaining_range <= 0) break;
    }
}

void WeaponSystem::apply_damage_impulse(Node* node, Vector2 impulse) {
    // if (RigidBody2D* rb = Object::cast_to<RigidBody2D>(node))
    // Esses casts agora funcionam pois incluímos os headers
    if (RigidBody2D* rb = Object::cast_to<RigidBody2D>(node)) {
        rb->apply_central_impulse(impulse);
    } else if (CharacterBody2D* cb = Object::cast_to<CharacterBody2D>(node)) {
        cb->set_velocity(cb->get_velocity() + impulse);
    }
}

void WeaponSystem::spawn_particles(Vector2 pos, Color color) {
    // Placeholder para partículas (pode conectar ao ParticleManager depois)
}