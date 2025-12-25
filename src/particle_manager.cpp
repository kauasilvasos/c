// particle_manager.cpp
#include "particle_manager.hpp"
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

void ParticleManager::_bind_methods() {
    ClassDB::bind_method(D_METHOD("emit", "pos", "count", "color", "speed_min", "speed_max", "size", "life_min", "life_max"), &ParticleManager::emit);
}

ParticleManager::ParticleManager() {
    // Reserva memória para evitar realocações frequentes
    particles.reserve(1000);
}

ParticleManager::~ParticleManager() {
    particles.clear();
}

void ParticleManager::_process(double delta) {
    if (particles.empty()) return;

    // Atualiza física
    for (auto it = particles.begin(); it != particles.end(); ) {
        // Integração de Euler simples
        it->pos += it->vel; // Nota: Em C++, assumimos step por frame ou ajustamos por delta. O original era por frame.
                            // Se quiser tempo real, use: it->pos += it->vel * (delta * 60.0);
        
        // Atrito (p[2] *= 0.95)
        it->vel *= FRICTION;

        // Vida
        it->life -= 1.0f * (float)(delta * 60.0f); // Normaliza para 60 FPS

        if (it->life <= 0) {
            // Remove swap (mais rápido que erase ordenado)
            *it = particles.back();
            particles.pop_back();
            // Não incrementa it, pois agora ele aponta para o elemento que veio do final
        } else {
            ++it;
        }
    }

    // Solicita redesenho
    queue_redraw();
}

void ParticleManager::_draw() {
    // Renderização em Batch via CanvasItem
    for (const auto& p : particles) {
        // Fade out baseado na vida
        Color c = p.color;
        // Opcional: c.a = p.life / p.max_life; 
        
        // Desenha retângulo
        Rect2 rect(p.pos.x - p.size/2, p.pos.y - p.size/2, p.size, p.size);
        draw_rect(rect, c, true);
    }
}

void ParticleManager::emit(Vector2 pos, int count, Color color, float speed_min, float speed_max, float size, float life_min, float life_max) {
    for (int i = 0; i < count; ++i) {
        ParticleData p;
        p.pos = pos;
        
        float angle = UtilityFunctions::randf() * Math_PI * 2.0f;
        float speed = UtilityFunctions::randf_range(speed_min, speed_max);
        
        p.vel = Vector2(cos(angle), sin(angle)) * speed;
        p.color = color;
        p.max_life = UtilityFunctions::randf_range(life_min, life_max);
        p.life = p.max_life;
        p.size = size;

        particles.push_back(p);
    }
}

void ParticleManager::emit_explosion(Vector2 pos) {
    // Atalho para Config.COLOR_EXPLOSION
    emit(pos, 20, Color(1.0, 0.78, 0.4), 2.0, 8.0, 4.0, 20.0, 40.0);
}