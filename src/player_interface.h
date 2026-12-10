#pragma once

#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/camera3d.hpp>

class Mech_Movement;

class player_interface: public godot::Node3D{
    GDCLASS(player_interface, godot::Node3D);
private:
    Mech_Movement *mech_movement_module_ptr;
    godot::Camera3D *camera_ptr = nullptr;
    double radar_ping_timer = 0.0f;
    double radar_ping_timer_max = 1.0f;
protected:
    static void _bind_methods();
public:
    player_interface();
    ~player_interface();
    uint64_t get_collision_id_for_comparision();
    int get_and_update_health(int update);

    void _process(double delta) override; 
    void _physics_process(double delta) override;   
    void _ready() override;
};