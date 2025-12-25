// map_system.cpp
#include "map_system.hpp"
#include <godot_cpp/classes/rectangle_shape2d.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/classes/world_environment.hpp>

using namespace godot;

void MapSystem::_bind_methods() {
    // Bindings se necessário para GDScript
    ClassDB::bind_method(D_METHOD("update_map", "player_pos"), &MapSystem::update_map);
    ClassDB::bind_method(D_METHOD("reset_map", "type"), &MapSystem::reset_map);

    BIND_ENUM_CONSTANT(ARENA);
    BIND_ENUM_CONSTANT(INFINITE);
}

MapSystem::MapSystem() {}
MapSystem::~MapSystem() {}

void MapSystem::_ready() {
    // Inicializa com Arena por padrão ou espere o GameManager chamar reset_map
}

void MapSystem::reset_map(MapType type) {
    current_map_type = type;
    
    // Limpa tudo
    for (Node* node : active_chunks) {
        if (node) node->queue_free(); // Deleta nós antigos
    }
    active_chunks.clear();
    
    if (type == ARENA) {
        load_arena();
    } else {
        load_infinite();
    }
}

// === CRIADORES DE ENTIDADES ===

void MapSystem::create_wall(Rect2 rect, Color color, bool is_grass) {
    StaticBody2D* wall = memnew(StaticBody2D);
    wall->set_position(rect.position + rect.size / 2.0f); // Centraliza, pois Shapes são centrados
    
    // Colisor
    CollisionShape2D* col = memnew(CollisionShape2D);
    Ref<RectangleShape2D> shape = memnew(RectangleShape2D);
    shape->set_size(rect.size);
    col->set_shape(shape);
    wall->add_child(col);
    
    // Visual (ColorRect para performance ou Sprite)
    ColorRect* viz = memnew(ColorRect);
    viz->set_size(rect.size);
    viz->set_position(-rect.size / 2.0f); // Offset para alinhar com o centro do corpo
    viz->set_color(color);
    wall->add_child(viz);

    // "Grama apenas se tiver espaço em cima"
    if (is_grass && rect.size.x > 20 && rect.size.y > 20) {
        ColorRect* grass = memnew(ColorRect);
        grass->set_size(Vector2(rect.size.x, 4));
        grass->set_position(Vector2(-rect.size.x / 2.0f, -rect.size.y / 2.0f));
        // Config.COLOR_GRASS (60, 180, 100) -> Convertido para float 0-1
        grass->set_color(Color(0.23, 0.7, 0.39)); 
        wall->add_child(grass);
    }
    
    add_child(wall);
    active_chunks.push_back(wall);
}

void MapSystem::create_freeze_zone(Rect2 rect) {
    //
    // No Godot, usamos Area2D para zonas de gatilho
    Area2D* freeze_area = memnew(Area2D);
    freeze_area->set_position(rect.position + rect.size / 2.0f);
    
    // Adiciona ao grupo para o Player detectar fácil: if area.is_in_group("freeze")
    freeze_area->add_to_group("freeze_zone"); 

    CollisionShape2D* col = memnew(CollisionShape2D);
    Ref<RectangleShape2D> shape = memnew(RectangleShape2D);
    shape->set_size(rect.size);
    col->set_shape(shape);
    freeze_area->add_child(col);

    // Visual Transparente
    ColorRect* viz = memnew(ColorRect);
    viz->set_size(rect.size);
    viz->set_position(-rect.size / 2.0f);
    // Cor: (100, 240, 255, 100) -> Alpha ~0.4
    viz->set_color(Color(0.4, 0.94, 1.0, 0.3)); 
    freeze_area->add_child(viz);
    
    // Borda Neon (Line2D ou ColorRect vazado)
    // Para simplificar, um ColorRect fino nas bordas ou shader. Vamos deixar simples.
    
    add_child(freeze_area);
    active_chunks.push_back(freeze_area);
}

// === LOGICA ARENA ===

void MapSystem::load_arena() {
    base_y = SCREEN_HEIGHT - 40;
    float w = SCREEN_WIDTH;
    float h = SCREEN_HEIGHT;

    // Cores
    Color color_ground(0.18, 0.22, 0.27); // (45, 55, 70)

    // 1. Caixa Fechada
    create_wall(Rect2(0, h-40, w, 40), color_ground, true); // Chão
    create_wall(Rect2(0, 0, w, 40), color_ground);          // Teto
    create_wall(Rect2(0, 0, 40, h), color_ground);          // Esq
    create_wall(Rect2(w-40, 0, 40, h), color_ground);       // Dir

    // 2. Plataformas Centrais
    create_wall(Rect2(w/2 - 100, h - 200, 200, 20), color_ground, true);
    create_wall(Rect2(200, h - 350, 150, 20), color_ground, true);
    create_wall(Rect2(w - 350, h - 350, 150, 20), color_ground, true);

    // 3. Pilares Freeze
    // Pilar Esquerdo (320, 200, 20, h - 250)
    create_freeze_zone(Rect2(320, 200, 20, h - 250));
    
    // Pilar Direito (w - 340, 200, 20, h - 250)
    create_freeze_zone(Rect2(w - 340, 200, 20, h - 250));

    // Bloco Flutuante (w/2 - 50, 100, 100, 100)
    create_freeze_zone(Rect2(w/2 - 50, 100, 100, 100));
}

// === LOGICA INFINITA ===

void MapSystem::load_infinite() {
    base_y = SCREEN_HEIGHT - 40;
    highest_point = base_y;
    center_x = SCREEN_WIDTH / 2.0f;
    
    // Chão inicial
    float half_w = (14 * TILE_SIZE) / 2.0f;
    Color color_ground(0.18, 0.22, 0.27);
    
    create_wall(Rect2(center_x - half_w, base_y, 14 * TILE_SIZE, TILE_SIZE), color_ground, true);

    // Gera chunks iniciais
    for (int i = 0; i < 5; ++i) {
        generate_chunk_infinite();
    }
}

void MapSystem::update_map(Vector2 player_pos) {
    if (current_map_type != INFINITE) return;

    // if player_y < highest_point + 1000: generate
    if (player_pos.y < highest_point + 1000.0f) {
        generate_chunk_infinite();
    }

    // Limpeza de chunks antigos
    if (!active_chunks.empty()) {
        clear_old_chunks(player_pos.y);
    }
}

void MapSystem::generate_chunk_infinite() {
    float start_y = highest_point;
    float end_y = start_y - CHUNK_HEIGHT;
    float current_y = start_y;
    
    int base_width_blocks = 14;
    Color color_ground(0.18, 0.22, 0.27);

    // Loop de geração vertical
    while (current_y > end_y) {
        current_y -= TILE_SIZE;
        
        float height_climbed = base_y - current_y;
        
        // Expansão do funil (triângulo invertido)
        int expansion = (int)(height_climbed / 80.0f) * TILE_SIZE;
        float current_half_width = ((base_width_blocks * TILE_SIZE) / 2.0f) + expansion;

        float left_x = center_x - current_half_width - TILE_SIZE;
        float right_x = center_x + current_half_width;

        // Paredes laterais do "Funil"
        create_wall(Rect2(left_x, current_y, TILE_SIZE, TILE_SIZE), color_ground);
        create_wall(Rect2(right_x, current_y, TILE_SIZE, TILE_SIZE), color_ground);

        // Plataformas Internas (Random)
        if (UtilityFunctions::randf() < 0.25f) {
            float inner_left = left_x + TILE_SIZE * 2;
            float inner_right = right_x - TILE_SIZE * 2;
            
            if (inner_right > inner_left) {
                int plat_w_blocks = UtilityFunctions::randi_range(3, 6);
                float plat_w = plat_w_blocks * TILE_SIZE;
                
                // Posição X aleatória dentro do funil
                float max_x = Math::max(inner_left, inner_right - plat_w);
                float plat_x = UtilityFunctions::randf_range(inner_left, max_x);
                
                // Alinha à grid
                plat_x = floor(plat_x / TILE_SIZE) * TILE_SIZE;

                // Chance de ser plataforma de GELO no modo infinito
                bool is_freeze = (UtilityFunctions::randf() < 0.15f); // 15% chance
                
                Rect2 plat_rect(plat_x, current_y, plat_w, (float)TILE_SIZE);
                
                if (is_freeze) {
                    create_freeze_zone(plat_rect);
                } else {
                    create_wall(plat_rect, color_ground, true);
                }
            }
        }
    }
    
    highest_point = end_y;
}

void MapSystem::clear_old_chunks(float player_y) {
    // Remove objetos muito abaixo do player para economizar memória
    float threshold = player_y + cleanup_threshold;
    
    while (!active_chunks.empty()) {
        Node* node = active_chunks.front();
        if (!node) {
            active_chunks.pop_front();
            continue;
        }
        
        Node2D* n2d = Object::cast_to<Node2D>(node);
        if (n2d && n2d->get_global_position().y > threshold) {
            node->queue_free();
            active_chunks.pop_front();
        } else {
            // Como geramos de baixo para cima (y decrescente), 
            // se o primeiro (mais baixo) ainda é válido, os outros também são.
            break; 
        }
    }
}