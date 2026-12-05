#pragma once

#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>

class Mech_Movement;

class enemy_interface: public godot::Node3D{
    GDCLASS(enemy_interface, godot::Node3D);
private:
    Mech_Movement *mech_movement_module_ptr = nullptr;
    godot::MeshInstance3D *mode_debug_mesh_ptr = nullptr;
    godot::Camera3D *camera_ptr = nullptr;

    //positional variables relative to player
    godot::Vector3 player_position = godot::Vector3(0,0,0);
    double euc_dist_to_player = 0.0f;
    double vertical_angle_diff_body = 0.0f;
    double horizontal_angle_diff_camera = 0.0f;
    double vertical_angle_diff_camera = 0.0f;
    godot::Vector3 player_movement_vector = godot::Vector3(0,0,0);

    double horizontal_tracking_adjust_offset = -1.0f;
    double vertical_tracking_adjust_offset = 9.5f;

    //boolean movement triggers
    bool bool_rotate_mech_right = false;
    bool bool_rotate_mech_left = false;
    bool bool_activate_look_up = false;
    bool bool_activate_look_down = false;
    bool bool_activate_move_mech_forward = false;
    bool bool_activate_move_mech_right = false;
    bool bool_activate_activate_thrust = false;
    bool bool_activate_fire_light_weapon = false;
    bool bool_activate_lock_horizontal_rotation = true;
    bool master_move = false;

    //obstacle detection stuff
    godot::Dictionary raycast_result[3];
    double ray_length = 75.0f;

    //player pursuit stuff
    double horizontal_angle_threshold_for_pursuit = 60.0f;
    double strafe_distance = 75.0f;
    
    //enemy state mode triggers
    bool obstacle_avoidance_mode = false;
    bool pursuit_mode = false;
    bool obstacle_avoidance_exited_mode = false; bool obstacle_avoidance_flag = false;
    bool reorient_mode = false;

    //timers
    double post_obstacle_avoidance_timer = 0.0f;
    double post_obstacle_avoidance_timer_limit = 2.0f;


protected:
    static void _bind_methods();
public:
    enemy_interface();
    ~enemy_interface();
    void receive_player_radar_ping(godot::Vector3 position);
    void obstacle_triple_raycast();
    void track_player_via_rotation();

    void _process(double delta) override; 
    void _physics_process(double delta) override;   
    void _ready() override;
};