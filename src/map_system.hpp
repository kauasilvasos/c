// src/map_system.hpp
#ifndef MAP_SYSTEM_HPP
#define MAP_SYSTEM_HPP

#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/static_body2d.hpp>
#include <godot_cpp/classes/area2d.hpp>
#include <godot_cpp/classes/collision_shape2d.hpp>
#include <godot_cpp/classes/color_rect.hpp>
#include <deque>

namespace godot {

class MapSystem : public Node2D {
    GDCLASS(MapSystem, Node2D)

public:
    enum MapType {
        ARENA,
        INFINITE
    };

private:
    MapType current_map_type = ARENA;
    
    const int TILE_SIZE = 40;
    const int CHUNK_HEIGHT = 600;
    const float SCREEN_WIDTH = 1280.0f; 
    const float SCREEN_HEIGHT = 720.0f;
    
    float highest_point = 0.0f;
    float base_y = 0.0f;
    float center_x = 0.0f;
    float cleanup_threshold = 2000.0f; 
    
    std::deque<Node*> active_chunks;

protected:
    static void _bind_methods();

public:
    MapSystem();
    ~MapSystem();

    void _ready() override;
    
    void update_map(Vector2 player_pos);
    
    void load_arena();
    void load_infinite();
    
    // ALTERADO: Recebe int para evitar erro de bind do Enum
    void reset_map(int type);

private:
    void generate_chunk_infinite();
    void create_wall(Rect2 rect, Color color, bool is_grass = false);
    void create_freeze_zone(Rect2 rect);
    void clear_old_chunks(float player_y);
};

// REMOVIDO: VARIANT_ENUM_CAST para evitar o erro de compilação.

} // namespace godot

#endif // MAP_SYSTEM_HPP