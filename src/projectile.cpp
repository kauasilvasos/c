// src/map_system.cpp
#include "map_system.hpp"
#include <godot_cpp/classes/rectangle_shape2d.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/classes/world_environment.hpp>

using namespace godot;

void MapSystem::_bind_methods() {
    ClassDB::bind_method(D_METHOD("update_map", "player_pos"), &MapSystem::update_map);
    // Alterado para aceitar int na assinatura
    ClassDB::bind_method(D_METHOD("reset_map", "type"), &MapSystem::reset_map);

    // Isso continua funcionando para expor as constantes
    BIND_ENUM_CONSTANT(ARENA);
    BIND_ENUM_CONSTANT(INFINITE);
}

MapSystem::MapSystem() {}
MapSystem::~MapSystem() {}

void MapSystem::_ready() {
    // Inicializa
}

// ALTERADO: Recebe int
void MapSystem::reset_map(int type) {
    // Cast seguro de int para Enum
    current_map_type = (MapType)type;
    
    for (Node* node : active_chunks) {
        if (node) node->queue_free(); 
    }
    active_chunks.clear();
    
    if (current_map_type == ARENA) {
        load_arena();
    } else {
        load_infinite();
    }
}

// ... (MANTENHA O RESTANTE DO CÓDIGO IGUAL: load_arena, load_infinite, create_wall, etc.) ...
// Copie as funções create_wall, create_freeze_zone, load_arena, load_infinite, 
// update_map, generate_chunk_infinite e clear_old_chunks do arquivo anterior.
// Elas não precisam de alteração.

void MapSystem::create_wall(Rect2 rect, Color color, bool is_grass) {
    StaticBody2D* wall = memnew(StaticBody2D);
    wall->set_position(rect.position + rect.size / 2.0f);
    
    CollisionShape2D* col = memnew(CollisionShape2D);
    Ref<RectangleShape2D> shape = memnew(RectangleShape2D);
    shape->set_size(rect.size);
    col->set_shape(shape);
    wall->add_child(col);
    
    ColorRect* viz = memnew(ColorRect);
    viz->set_size(rect.size);
    viz->set_position(-rect.size / 2.0f); 
    viz->set_color(color);
    wall->add_child(viz);

    if (is_grass && rect.size.x > 20 && rect.size.y > 20) {
        ColorRect* grass = memnew(ColorRect);
        grass->set_size(Vector2(rect.size.x, 4));
        grass->set_position(Vector2(-rect.size.x / 2.0f, -rect.size.y / 2.0f));
        grass->set_color(Color(0.23, 0.7, 0.39)); 
        wall->add_child(grass);
    }
    
    add_child(wall);
    active_chunks.push_back(wall);
}

void MapSystem::create_freeze_zone(Rect2 rect) {
    Area2D* freeze_area = memnew(Area2D);
    freeze_area->set_position(rect.position + rect.size / 2.0f);
    freeze_area->add_to_group("freeze_zone"); 

    CollisionShape2D* col = memnew(CollisionShape2D);
    Ref<RectangleShape2D> shape = memnew(RectangleShape2D);
    shape->set_size(rect.size);
    col->set_shape(shape);
    freeze_area->add_child(col);

    ColorRect* viz = memnew(ColorRect);
    viz->set_size(rect.size);
    viz->set_position(-rect.size / 2.0f);
    viz->set_color(Color(0.4, 0.94, 1.0, 0.3)); 
    freeze_area->add_child(viz);
    
    add_child(freeze_area);
    active_chunks.push_back(freeze_area);
}

void MapSystem::load_arena() {
    base_y = SCREEN_HEIGHT - 40;
    float w = SCREEN_WIDTH;
    float h = SCREEN_HEIGHT;
    Color color_ground(0.18, 0.22, 0.27); 

    create_wall(Rect2(0, h-40, w, 40), color_ground, true); 
    create_wall(Rect2(0, 0, w, 40), color_ground);          
    create_wall(Rect2(0, 0, 40, h), color_ground);          
    create_wall(Rect2(w-40, 0, 40, h), color_ground);       

    create_wall(Rect2(w/2 - 100, h - 200, 200, 20), color_ground, true);
    create_wall(Rect2(200, h - 350, 150, 20), color_ground, true);
    create_wall(Rect2(w - 350, h - 350, 150, 20), color_ground, true);

    create_freeze_zone(Rect2(320, 200, 20, h - 250));
    create_freeze_zone(Rect2(w - 340, 200, 20, h - 250));
    create_freeze_zone(Rect2(w/2 - 50, 100, 100, 100));
}

void MapSystem::load_infinite() {
    base_y = SCREEN_HEIGHT - 40;
    highest_point = base_y;
    center_x = SCREEN_WIDTH / 2.0f;
    
    float half_w = (14 * TILE_SIZE) / 2.0f;
    Color color_ground(0.18, 0.22, 0.27);
    
    create_wall(Rect2(center_x - half_w, base_y, 14 * TILE_SIZE, TILE_SIZE), color_ground, true);

    for (int i = 0; i < 5; ++i) {
        generate_chunk_infinite();
    }
}

void MapSystem::update_map(Vector2 player_pos) {
    if (current_map_type != INFINITE) return;

    if (player_pos.y < highest_point + 1000.0f) {
        generate_chunk_infinite();
    }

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

    while (current_y > end_y) {
        current_y -= TILE_SIZE;
        float height_climbed = base_y - current_y;
        int expansion = (int)(height_climbed / 80.0f) * TILE_SIZE;
        float current_half_width = ((base_width_blocks * TILE_SIZE) / 2.0f) + expansion;

        float left_x = center_x - current_half_width - TILE_SIZE;
        float right_x = center_x + current_half_width;

        create_wall(Rect2(left_x, current_y, TILE_SIZE, TILE_SIZE), color_ground);
        create_wall(Rect2(right_x, current_y, TILE_SIZE, TILE_SIZE), color_ground);

        if (UtilityFunctions::randf() < 0.25f) {
            float inner_left = left_x + TILE_SIZE * 2;
            float inner_right = right_x - TILE_SIZE * 2;
            
            if (inner_right > inner_left) {
                int plat_w_blocks = UtilityFunctions::randi_range(3, 6);
                float plat_w = plat_w_blocks * TILE_SIZE;
                float max_x = Math::max(inner_left, inner_right - plat_w);
                float plat_x = UtilityFunctions::randf_range(inner_left, max_x);
                plat_x = floor(plat_x / TILE_SIZE) * TILE_SIZE;

                bool is_freeze = (UtilityFunctions::randf() < 0.15f); 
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
            break; 
        }
    }
}