// player.cpp
#include "player.hpp"
#include "hook_solver.hpp" // Certifique-se de incluir seu solver
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/world_2d.hpp>
#include <godot_cpp/classes/physics_ray_query_parameters2d.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <cmath>

using namespace godot;

void Player::_bind_methods() {
    ClassDB::bind_method(D_METHOD("get_current_gear"), &Player::get_current_gear);
}

Player::Player() {
    // Inicialização
}

Player::~Player() {
    hooked_body = nullptr;
    // Não deletar weapon_system/particle_manager aqui pois pertencem ao GameManager
}

void Player::_ready() {
    // Cria visuais programaticamente se não existirem na cena instanciada
    if (!rope_visual) {
        rope_visual = memnew(Line2D);
        rope_visual->set_width(3.0f);
        add_child(rope_visual);
    }
    
    // Cria Area de detecção corporal para o Freeze (BodyArea)
    Area2D* body_area = memnew(Area2D);
    body_area->set_name("BodyArea");
    CollisionShape2D* col = memnew(CollisionShape2D);
    Ref<RectangleShape2D> shape = memnew(RectangleShape2D);
    shape->set_size(Vector2(30, 30)); // Tamanho do player
    col->set_shape(shape);
    body_area->add_child(col);
    add_child(body_area);
}

// Setters de Dependência
void Player::set_particle_manager(ParticleManager* pm) { particle_manager = pm; }
void Player::set_weapon_system(WeaponSystem* ws) { weapon_system = ws; }
int Player::get_current_gear() const { return current_gear; }

void Player::_input(const Ref<InputEvent>& event) {
    if (is_frozen) return; //

    Ref<InputEventMouseButton> mb = event;
    if (mb.is_valid() && mb->is_pressed()) {
        // --- TROCA DE MARCHAS ---
        if (mb->get_button_index() == MouseButton::MOUSE_BUTTON_WHEEL_UP) {
            current_gear = Math::min(current_gear + 1, (int)GEAR_STRONG);
        } else if (mb->get_button_index() == MouseButton::MOUSE_BUTTON_WHEEL_DOWN) {
            current_gear = Math::max(current_gear - 1, (int)GEAR_WEAK);
        } 
        // --- USO DE ARMAS (Clique Esquerdo) ---
        else if (mb->get_button_index() == MouseButton::MOUSE_BUTTON_LEFT) {
            if (shoot_cooldown <= 0) {
                // Exemplo: Usar Rifle (assumindo ID 2 ou padrão)
                // No Python era 'weapon1' e 'weapon2'. Aqui simplifico para Rifle no clique esquerdo.
                if (weapon_system) {
                    Vector2 mouse_pos = get_global_mouse_position();
                    Vector2 dir = (mouse_pos - get_global_position()).normalized();
                    
                    // Lógica do Rifle
                    weapon_system->fire_rifle(get_global_position(), dir, this);
                    
                    // Recuo (Knockback)
                    Vector2 recoil = -dir * 200.0f; // Ajuste força
                    set_velocity(get_velocity() + recoil);
                    
                    shoot_cooldown = 0.5f; // Segundos
                    trauma = 0.3f; // Shake leve
                }
            }
        }
        // --- DISPARAR GANCHO (Clique Direito) ---
        else if (mb->get_button_index() == MouseButton::MOUSE_BUTTON_RIGHT) {
             if (hook_state == IDLE) {
                hook_state = FLYING;
                Vector2 mouse_pos = get_global_mouse_position();
                Vector2 dir = (mouse_pos - get_global_position()).normalized();
                hook_pos = get_global_position();
                hook_vel = dir * HOOK_SPEED;
                hook_active_time = 0.0f;
            }
        }
    }
    
    // Soltar gancho
    if (Input::get_singleton()->is_action_just_released("hook_action")) { // Ou checar MouseButton release
        hook_state = IDLE;
        hooked_body = nullptr;
        if (rope_visual) rope_visual->set_visible(false);
    }
}

void Player::_physics_process(double delta) {
    // 0. Cooldowns e Timers
    if (shoot_cooldown > 0) shoot_cooldown -= delta;

    // === DETECÇÃO DE FREEZE ===
    Area2D* body_area = Object::cast_to<Area2D>(get_node_or_null("BodyArea"));
    if (body_area) {
        TypedArray<Area2D> areas = body_area->get_overlapping_areas();
        bool in_freeze_zone = false;
        for(int i=0; i < areas.size(); i++) {
            Area2D* area = Object::cast_to<Area2D>(areas[i]);
            if (area && area->is_in_group("freeze_zone")) {
                in_freeze_zone = true;
                break;
            }
        }
        
        if (in_freeze_zone) {
             // Entrou no gelo
             if (!this->is_frozen) {
                 this->is_frozen = true;
                 this->freeze_timer = 2.5f; // 150 frames @ 60fps ~ 2.5s
                 this->is_slippery = false;
                 
                 // Quebra o gancho ao congelar
                 this->hook_state = IDLE;
                 this->hooked_body = nullptr;
                 if (rope_visual) rope_visual->set_visible(false);
             }
        } else {
            // Saiu da zona, decrementa timer
            if (is_frozen) {
                freeze_timer -= delta;
                if (freeze_timer <= 0) {
                    is_frozen = false;
                    is_slippery = true;
                    slippery_timer = 1.1f; // 66 frames ~ 1.1s
                }
            }
        }
    }
    
    // Efeito Slippery timer
    if (is_slippery) {
        slippery_timer -= delta;
        if (slippery_timer <= 0) is_slippery = false;
    }

    // === MOVIMENTAÇÃO ===
    Vector2 vel = get_velocity();
    
    // 1. Gravidade
    if (!is_on_floor()) {
        vel.y += GRAVITY * delta;
    }
    
    // 2. Input Horizontal
    float dir = 0.0f;
    if (!is_frozen) {
        dir = Input::get_singleton()->get_axis("ui_left", "ui_right");
    }
    
    // Física de Atrito (Frozen vs Slippery vs Normal)
    float friction = 0.2f; // Chão normal
    float accel = 0.1f;    // Aceleração normal
    
    if (is_frozen) {
        friction = 0.005f; // Quase nada
        accel = 0.0f;      // Sem controle
        dir = 0;
    } else if (is_slippery) {
        friction = 0.02f;  // Escorregadio
    } else if (!is_on_floor()) {
        friction = 0.05f;  // Ar
    }

    if (dir != 0) {
        vel.x = Math::lerp(vel.x, dir * MOVE_SPEED, accel); 
    } else {
        vel.x = Math::lerp(vel.x, 0.0f, friction); 
    }
    
    // 3. Pulo
    if (Input::get_singleton()->is_action_just_pressed("ui_accept") && is_on_floor() && !is_frozen) {
        vel.y = JUMP_FORCE;
        // Partículas de pulo
        if (particle_manager) 
            particle_manager->emit(get_global_position() + Vector2(0, 15), 5, Color(1,1,1), 1, 3, 2, 10, 20);
    }
    
    // === FÍSICA DO GANCHO ===
    if (hook_state == ATTACHED) {
        // ... (Lógica do HookSolver mantida da sua versão anterior) ...
        // Importante: use 'delta' passado no physics_process
        
        Node2D* target_node = (hooked_body) ? hooked_body : nullptr; 
        
        float stiffness = 0.035f; 
        float mass_scale = 1.0f;
        
        if (current_gear == GEAR_NEUTRAL && hooked_body) mass_scale = 5.0f;
        else if (current_gear == GEAR_STRONG) stiffness *= 2.0f;
        else if (current_gear == GEAR_WEAK) stiffness *= 0.25f;

        // Chama solver estático
        auto result = HookSolver::solve(
            this, target_node, hook_pos, rope_length, 
            stiffness, 0.9f, mass_scale, delta
        );

        vel += result.impulse_agent; // Soma impulso à velocidade atual
        
        if (hooked_body) {
            hooked_body->apply_central_impulse(result.impulse_dummy);
        }
    }

    // Aplica Movimento
    set_velocity(vel);
    move_and_slide(); 

    // === UPDATES FINAIS ===
    update_hook(delta);
    update_visuals();
    apply_camera_shake(delta);
}

void Player::update_hook(double delta) {
    if (hook_state == IDLE) return;

    if (hook_state == FLYING) {
        // Lógica de projétil
        Vector2 prev_pos = hook_pos;
        hook_pos += hook_vel * delta;
        
        // Raycast manual para detecção precisa entre frame anterior e atual
        PhysicsDirectSpaceState2D *space_state = get_world_2d()->get_direct_space_state();
        Ref<PhysicsRayQueryParameters2D> query = PhysicsRayQueryParameters2D::create(prev_pos, hook_pos);
        // Excluir o próprio player da colisão
        query->set_exclude(TypedArray<RID>()); // Adicione o RID do player aqui se necessário
        
        Dictionary result = space_state->intersect_ray(query);

        if (!result.is_empty()) {
            hook_pos = result["position"];
            hook_state = ATTACHED;
            rope_length = get_global_position().distance_to(hook_pos);
            hook_active_time = 0.0f;
            
            // Verifica se atingiu um Corpo Rigido (Dummy/Inimigo)
            Node* collider = Object::cast_to<Node>(result["collider"]);
            hooked_body = Object::cast_to<RigidBody2D>(collider);
            
            if (hooked_body) {
                // Guarda o offset local para acompanhar a rotação/movimento do inimigo
                hooked_body_offset = hooked_body->get_global_transform().affine_inverse().xform(hook_pos);
            }

            // Trauma na câmera ao impactar
            trauma = 0.4f; 
        }

        // Limite de alcance
        if (get_global_position().distance_to(hook_pos) > HOOK_RANGE) {
            hook_state = IDLE;
        }
    } 
    else if (hook_state == ATTACHED) {
        solve_hook_physics(delta);
    }
}

// === TRADUÇÃO DA MATEMÁTICA DO HOOK_SOLVER.PY ===
void Player::solve_hook_physics(double delta) {
    hook_active_time += delta;

    // Atualiza posição do gancho se estiver preso em objeto móvel
    if (hooked_body) {
        hook_pos = hooked_body->get_global_transform().xform(hooked_body_offset);
    }

    Vector2 p1 = get_global_position();
    Vector2 p2 = hook_pos;
    Vector2 delta_pos = p2 - p1;
    float current_dist = delta_pos.length();

    // Definição de alvo e rigidez baseada na Marcha
    float target_len = 20.0f; // Puxar até encostar
    float stiffness = 0.05f;  // Base stiffness (ajuste conforme delta time do Godot)

    // Lógica das Marchas
    if (current_gear == GEAR_WEAK) {
        stiffness *= 0.25f; // Slack
    } else if (current_gear == GEAR_NEUTRAL) {
        if (hooked_body) {
            stiffness *= 0.8f; // Puxão médio em inimigos
        } else {
            // Pêndulo em parede: mantém comprimento atual
            target_len = rope_length; 
            stiffness *= 1.2f;
        }
    } else if (current_gear == GEAR_STRONG) {
        stiffness *= 2.0f; // Forte
    }

    // Ramp up force
    float ramp = Math::pow(Math::min(1.0f, hook_active_time / 0.2f), 1.5f);
    stiffness *= ramp;

    // Cálculo da força (HookSolver.solve_distance_constraint)
    if (current_dist < 0.001f || current_dist <= target_len) return;

    Vector2 normal = delta_pos / current_dist;
    float error = current_dist - target_len;

    // Massas Inversas
    float w_agent = 1.0f; // Massa do player normalizada
    float w_dummy = (hooked_body) ? (1.0f / hooked_body->get_mass()) : 0.0f;

    // Vantagem de Altura (High Ground)
    // Se o Agente estiver ACIMA do Dummy, o Dummy fica "mais leve" (sobe fácil)
    if (hooked_body && p1.y < p2.y) {
        w_dummy *= 2.5f; 
    }
    
    // Se estiver na marcha NEUTRA puxando inimigo, aumentamos w_dummy artificialmente
    // para que o PLAYER vá até o inimigo, e não o contrário
    if (current_gear == GEAR_NEUTRAL && hooked_body) {
        w_dummy *= 0.2f; // Dummy fica pesado, player é puxado
    }

    float w_total = w_agent + w_dummy;
    if (w_total <= 0.00001f) return;

    // Magnitude da correção
    float correction_mag = (error / w_total) * stiffness;

    // Aplica impulso ao Player (CharacterBody2D usa Velocity)
    Vector2 impulse_agent = normal * (correction_mag * w_agent);
    set_velocity(get_velocity() + impulse_agent * 60.0f); // *60 compensa o delta se stiffness for baixo

    // Aplica impulso ao Alvo (RigidBody2D)
    if (hooked_body) {
        Vector2 impulse_dummy = -normal * (correction_mag * w_dummy);
        // apply_central_impulse é thread-safe no Godot 4 PhysicsServer? 
        // Em _physics_process é seguro.
        hooked_body->apply_central_impulse(impulse_dummy * 10.0f); 
    }
}

float Player::get_inverse_mass(Node* node) {
    // Utilitário simples
    RigidBody2D* rb = Object::cast_to<RigidBody2D>(node);
    if (rb) return 1.0f / rb->get_mass();
    return 0.0f; // Massa infinita (StaticBody)
}

void Player::update_visuals() {
    if (rope_visual) {
        if (hook_state != IDLE) {
            rope_visual->set_visible(true);
            rope_visual->clear_points();
            rope_visual->add_point(to_local(get_global_position())); // Origem (player) local
            rope_visual->add_point(to_local(hook_pos));              // Destino (hook) local
            
            // Cor baseada na tensão/marcha
            Color color;
            if (current_gear == GEAR_WEAK) color = Color(0.2, 1.0, 0.2); // Verde
            else if (current_gear == GEAR_NEUTRAL) color = Color(1.0, 1.0, 0.0); // Amarelo
            else color = Color(1.0, 0.2, 0.2); // Vermelho
            
            rope_visual->set_default_color(color);
        } else {
            rope_visual->set_visible(false);
        }
    }
}

void Player::apply_camera_shake(double delta) {
    if (trauma > 0 && camera) {
        trauma = Math::max(trauma - (float)(trauma_decay * delta), 0.0f);
        float shake = trauma * trauma; // Quadrático ("Trauma" feel)
        float angle = UtilityFunctions::randf() * Math_PI * 2;
        Vector2 offset = Vector2(cos(angle), sin(angle)) * shake * 50.0f; // Max 50px offset
        camera->set_offset(offset);
    }
}