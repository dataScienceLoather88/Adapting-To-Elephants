#include "enemy_interface.h"
#include "mech_movement.h"
#include "collision_layers_and_masks.h"

#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/method_bind.hpp>
#include <godot_cpp/classes/engine.hpp>

#include <godot_cpp/classes/world3d.hpp>
#include <godot_cpp/classes/physics_direct_space_state3d.hpp>
#include <godot_cpp/classes/physics_ray_query_parameters3d.hpp>
#include <godot_cpp/classes/material.hpp>

enemy_interface::enemy_interface(){}
enemy_interface::~enemy_interface(){}

void enemy_interface::_bind_methods(){
    godot::ClassDB::bind_method(godot::D_METHOD("receive_player_radar_ping", "position"), &enemy_interface::receive_player_radar_ping);

}

void enemy_interface::_process(double delta){}

void enemy_interface::_physics_process(double delta){
    if(godot::Engine::get_singleton()->is_editor_hint()){
        return;
    }

    //any timer updates r handled here
    this->post_obstacle_avoidance_timer += delta;

    //raycastying and obstacle detection
    this->obstacle_triple_raycast();

    //mode selection
    if(this->euc_dist_to_player > this->strafe_distance){
        this->pursuit_mode = true;
    }

    if(this->euc_dist_to_player <= this->strafe_distance){
        this->pursuit_mode = false;
        this->strafe_mode = true;        
    }

    if(this->middle_bucket_criteria >= this->middle_bucket_threshold){
        this->obstacle_avoidance_mode = true;
        this->pursuit_mode = false;
        this->strafe_mode = false;
        
        if(this->left_bucket_criteria >= this->left_bucket_threshold && this->right_bucket_criteria >= this->right_bucket_threshold){
            this->obstacle_avoidance_mode = false;
            this->reorient_mode = true;
            this->obstacle_avoidance_flag = false; 
            //obstacle avoidance would have been triggered last frame to warrant this so this flag must be 0- 
            //-as to not trigger post avoidance mode from the obstacle avoidance mode flag being set to 0 here
        }
    }

    if(this->obstacle_avoidance_flag && !this->obstacle_avoidance_mode){
        this->obstacle_avoidance_exited_mode = true;
        this->pursuit_mode = false;
        this->strafe_mode = false;
    }

    if(this->set_reorient_next_frame){
        this->reorient_mode = true;
        this->obstacle_avoidance_mode = false;
    }

    //debug 
    if(1){
        if (this->mode_debug_mesh_ptr != nullptr) {
            if (this->reorient_mode) {
                this->mode_debug_mesh_ptr->get_surface_override_material(0)->set("albedo_color", godot::Color(1.0f, 0.2f, 0.2f, 0.65f));
            } 
            else if (this->obstacle_avoidance_mode) {
                this->mode_debug_mesh_ptr->get_surface_override_material(0)->set("albedo_color", godot::Color(1.0f, 0.85f, 0.1f, 0.65f));
            } 
            else if (this->obstacle_avoidance_exited_mode) {
                this->mode_debug_mesh_ptr->get_surface_override_material(0)->set("albedo_color", godot::Color(0.2f, 0.6f, 1.0f, 0.65f));
            } 
            else if (this->pursuit_mode) {
                this->mode_debug_mesh_ptr->get_surface_override_material(0)->set("albedo_color", godot::Color(0.2f, 1.0f, 0.4f, 0.55f));
            } 
            else if (this->strafe_mode) {
                this->mode_debug_mesh_ptr->get_surface_override_material(0)->set("albedo_color", godot::Color(0.72f, 0.38f, 1.0f, 0.65f));
            }
            else {
                this->mode_debug_mesh_ptr->get_surface_override_material(0)->set("albedo_color", godot::Color(0.7f, 0.7f, 0.7f, 0.35f));
            }
        }
    }

    //pursuit mode skeleton-----------------
    if(this->pursuit_mode){
        //mech orientation
        this->track_player_via_rotation();

        if(godot::Math::abs(this->horizontal_angle_diff_camera) < this->horizontal_angle_threshold_for_pursuit
            && this->euc_dist_to_player > this->strafe_distance){
            this->master_move_parallel = true;
            this->bool_activate_move_mech_forward = true;
        }
        
        this->pursuit_mode = false;
    }

    //Obstacle avoidance skeleton------------------------
    if(this->obstacle_avoidance_mode){
        int left_open = 0;
        int right_open = 0;
        if(!(left_bucket_criteria >= left_bucket_threshold)){left_open = 1;}
        if(!(right_bucket_criteria >= right_bucket_threshold)){right_open = 1;}

        this->master_move_parallel = true;
        this->master_move_perpendicular = true;

        this->bool_activate_move_mech_forward = true;
        if(left_open && !right_open){
            this->bool_activate_move_mech_right = false;
        }
        else if(!left_open && right_open){
            this->bool_activate_move_mech_right = true;
        }
        else if(left_open && right_open){
            this->bool_activate_move_mech_right = false;
        }
        else {
            this->master_move_parallel = true;
            this->master_move_perpendicular = true;
        }

        this->obstacle_avoidance_mode = false;
        this->obstacle_avoidance_flag = true;

        //reset timer here
        this->post_obstacle_avoidance_timer = 0.0f;
    }

    //obstacle avoidance exited mode-----------------------------------
    if(this->obstacle_avoidance_exited_mode){
        //check timer
        if(this->post_obstacle_avoidance_timer >= this->post_obstacle_avoidance_timer_limit){
            this->obstacle_avoidance_flag = false;
        }

        this->master_move_parallel = true;
        this->bool_activate_move_mech_forward = true;

        this->obstacle_avoidance_exited_mode = false;
    }

    if(this->reorient_mode){
        this->bool_rotate_mech_right = true;
        this->bool_activate_move_mech_forward = false; //move backwards while rotating to find a clear path. Simple steps for now
        this->master_move_parallel = true;

        this->reorient_mode = false;

        this->set_reorient_next_frame = true;
        if(this->middle_bucket_criteria < this->middle_bucket_threshold){ //forward bucket detects no obstacles
            this->set_reorient_next_frame = false;
        }
    }

    if(this->strafe_mode){
        this->track_player_via_rotation();
        this->master_move_parallel = true;
        this->master_move_perpendicular = true;
        if(this->euc_dist_to_player > this->strafing_threshold){
            this->bool_activate_move_mech_forward = true;
        }
        else if (this->euc_dist_to_player < this->strafing_threshold){
            this->bool_activate_move_mech_forward = false;
        }
        this->bool_activate_move_mech_right = true;
        this->bool_activate_fire_light_weapon = true;
        
        this->strafe_mode = false;
    }

    //debug
    if(0){
        godot::UtilityFunctions::print("master move: ", this->master_move_parallel, this->master_move_perpendicular);
        godot::UtilityFunctions::print("move forward: ", this->bool_activate_move_mech_forward);
        godot::UtilityFunctions::print("rotate right: ", this->bool_rotate_mech_right);
    }

    //rotation lock
    if(this->bool_activate_lock_horizontal_rotation){
        this->mech_movement_module_ptr->activate_lock_horizontal_rotation();
        this->bool_activate_lock_horizontal_rotation = false;
    }

    //rotation executionn
    if(this->bool_rotate_mech_right){
        this->mech_movement_module_ptr->activate_rotate_mech_right(); 
        this->bool_rotate_mech_right = false;
    }
    if(this->bool_rotate_mech_left){
        this->mech_movement_module_ptr->activate_rotate_mech_left(); 
        this->bool_rotate_mech_left = false;
    }

    //movement execution
    if(this->master_move_parallel && this->bool_activate_move_mech_forward){
        this->mech_movement_module_ptr->activate_move_mech_forward();
        this->master_move_parallel = false;
    }
    if(this->master_move_parallel && !this->bool_activate_move_mech_forward){
        this->mech_movement_module_ptr->activate_move_mech_back();
        this->master_move_parallel = false;
    }
    if(this->master_move_perpendicular && this->bool_activate_move_mech_right){
        this->mech_movement_module_ptr->activate_move_mech_right();
        this->master_move_perpendicular = false;
    }
    if(this->master_move_perpendicular && !this->bool_activate_move_mech_right){
        this->mech_movement_module_ptr->activate_move_mech_left();
        this->master_move_perpendicular = false;
    }

    //thrusting
    if(this->bool_activate_activate_thrust){this->mech_movement_module_ptr->activate_activate_thrust(); this->bool_activate_activate_thrust = false;}
    else{this->mech_movement_module_ptr->deactivate_activate_thrust();}

    //attacking
    if(this->bool_activate_fire_light_weapon){this->mech_movement_module_ptr->activate_fire_light_weapon(); this->bool_activate_fire_light_weapon = false;}
}


void enemy_interface::receive_player_radar_ping(godot::Vector3 position){
    
    godot::Vector3 self_position = this->mech_movement_module_ptr->get_global_position();

    //euclidean dist from self to player
    this->euc_dist_to_player = self_position.distance_to(position);

    //vertical angle diff from self to player (will be used 2 tell whether the enemy is approaching from above or below)
    {
        godot::Vector2 xz_projection_player = godot::Vector2(position.x, position.z);
        godot::Vector2 xz_projection_self = godot::Vector2(self_position.x, self_position.z);
        double base = xz_projection_player.distance_to(xz_projection_self);
        double hyp = self_position.distance_to(position);
        this->vertical_angle_diff_body = godot::Math::rad_to_deg(godot::Math::acos(base/hyp));
    }

    //calculating the uhhh orientation differences for aiming
    {
        godot::Vector3 vec_enemy_to_player = position - self_position;
        godot::Vector3 vec_camera_forward = -1 * this->camera_ptr->get_global_transform().basis.get_column(2);

        godot::Vector2 xz_E2P = godot::Vector2(vec_enemy_to_player.x, vec_enemy_to_player.z);
        godot::Vector2 xz_CF = godot::Vector2(vec_camera_forward.x, vec_camera_forward.z);
        this->horizontal_angle_diff_camera = godot::Math::atan2((xz_E2P.x * xz_CF.y) - (xz_E2P.y * xz_CF.x), (xz_E2P.x * xz_CF.x) + (xz_E2P.y * xz_CF.y));
        //this->horizontal_angle_diff_camera = godot::Math::acos((xz_E2P.dot(xz_CF))/((xz_E2P.length() * xz_CF.length()) + 0.000001f));
        this->horizontal_angle_diff_camera = godot::Math::rad_to_deg(this->horizontal_angle_diff_camera);
        //if(xz_E2P.x < 0.0f){this->horizontal_angle_diff_camera *= -1;}

        godot::Vector2 zy_E2P = godot::Vector2(godot::Math::abs(vec_enemy_to_player.z), vec_enemy_to_player.y);
        godot::Vector2 zy_CF = godot::Vector2(godot::Math::abs(vec_camera_forward.z), vec_camera_forward.y);
        this->vertical_angle_diff_camera = godot::Math::atan2((zy_E2P.x * zy_CF.y) - (zy_E2P.y * zy_CF.x), (zy_E2P.x * zy_CF.x) + (zy_E2P.y * zy_CF.y));
        //this->vertical_angle_diff_camera = godot::Math::acos((zy_E2P.dot(zy_CF))/(zy_E2P.length() * zy_CF.length()));
        this->vertical_angle_diff_camera = godot::Math::rad_to_deg(this->vertical_angle_diff_camera);
        this->vertical_angle_diff_camera *= -1;

        
        //godot::UtilityFunctions::print("vert camera diff debug");
        //godot::UtilityFunctions::print(vec_enemy_to_player);
        //godot::UtilityFunctions::print(zy_E2P);
        //godot::UtilityFunctions::print(vec_camera_forward);
        //godot::UtilityFunctions::print(zy_CF);
        //godot::UtilityFunctions::print(this->bool_activate_look_down);
        //godot::UtilityFunctions::print(this->bool_activate_look_up);
        
    }

    this->player_movement_vector = position - this->player_position;

    //update player position at the end after calculations
    this->player_position = position;

    //godot::UtilityFunctions::print("player position update on enemy radar:");
    //godot::UtilityFunctions::print(this->player_position);
    //godot::UtilityFunctions::print(this->euc_dist_to_player);
    //godot::UtilityFunctions::print(this->vertical_angle_diff_body);
    //godot::UtilityFunctions::print(this->horizontal_angle_diff_camera);
    //godot::UtilityFunctions::print(this->vertical_angle_diff_camera);
    //godot::UtilityFunctions::print(this->player_movement_vector);
    
}

void enemy_interface::obstacle_triple_raycast(){
    godot::Ref<godot::World3D> world_3d = this->get_world_3d();
    if (world_3d.is_null()) {
        return;
    }

    godot::PhysicsDirectSpaceState3D *space_state = world_3d->get_direct_space_state();
    if (space_state == nullptr) {
        return;
    }

    godot::Vector3 origin = this->camera_ptr->get_global_transform().origin;
    godot::Basis cam_basis = this->camera_ptr->get_global_transform().basis;

    godot::Vector3 forward = (-cam_basis.get_column(2)).normalized();
    godot::Vector3 right = cam_basis.get_column(0).normalized();
    godot::Vector3 up = cam_basis.get_column(1).normalized();

    float pitch_angle = godot::Math::deg_to_rad(11.0f);

    // Pitch forward and up together first
    godot::Vector3 pitched_forward = forward.rotated(right, pitch_angle).normalized();
    godot::Vector3 pitched_up = up.rotated(right, pitch_angle).normalized();

    godot::TypedArray<godot::RID> exclude;
    exclude.push_back(this->mech_movement_module_ptr->get_rid());

    const int num_rays = static_cast<int>(this->field_of_view_degrees / this->ray_angle_difference_degrees) + 1;
    const double half_fov = this->field_of_view_degrees * 0.5;

    this->left_bucket_criteria = 0;
    this->right_bucket_criteria = 0;
    this->middle_bucket_criteria = 0;

    // Fan from left (+half_fov) to right (-half_fov)
    for (int i = 0; i < num_rays; ++i) {
        double current_angle_deg = half_fov - (i * this->ray_angle_difference_degrees);
        float yaw_rad = godot::Math::deg_to_rad(static_cast<float>(current_angle_deg));

        godot::Vector3 ray_dir = pitched_forward.rotated(pitched_up, yaw_rad).normalized();
        godot::Vector3 ray_end = origin + (ray_dir * this->ray_length);

        godot::Ref<godot::PhysicsRayQueryParameters3D> query =
            godot::PhysicsRayQueryParameters3D::create(origin, ray_end, WALL_LAYER);
        query->set_collide_with_areas(true);
        query->set_exclude(exclude);

        this->raycast_result[i] = space_state->intersect_ray(query);

        if (!this->raycast_result[i].is_empty()) {
            if (current_angle_deg >= static_cast<double>(left_bucket_angle_thresh)) {
                ++left_bucket_criteria;
            } else if (current_angle_deg >= static_cast<double>(middle_bucket_angle_thresh)) {
                ++middle_bucket_criteria;
            } else if (current_angle_deg >= static_cast<double>(right_bucket_angle_thresh)) {
                ++right_bucket_criteria;
            }
        }
    }

    //debug
    if(0){
        for (int i = 0; i < num_rays; i++) {
            godot::Dictionary current_result = this->raycast_result[i];
            if (!current_result.is_empty()) {
                godot::Vector3 hit_pos = current_result["position"];
                godot::Vector3 hit_normal = current_result["normal"];
                godot::Object *collider = godot::Object::cast_to<godot::Object>(current_result["collider"]);

                godot::UtilityFunctions::print(
                    "Ray [", i, "] Hit | Pos: ", hit_pos,
                    " | Normal: ", hit_normal,
                    " | Collider: ", collider ? collider->get_class() : "null"
                );
            } else {
                godot::UtilityFunctions::print("Ray [", i, "] Miss");
            }
        }
        godot::UtilityFunctions::print("--------------------------");
    }

    //debug
    if(0){
        godot::UtilityFunctions::print(
        godot::String("RAYS [0..12] empty: ") +
        godot::String::num_int64(this->raycast_result[0].is_empty()) + " " +
        godot::String::num_int64(this->raycast_result[1].is_empty()) + " " +
        godot::String::num_int64(this->raycast_result[2].is_empty()) + " " +
        godot::String::num_int64(this->raycast_result[3].is_empty()) + " " +
        godot::String::num_int64(this->raycast_result[4].is_empty()) + " " +
        godot::String::num_int64(this->raycast_result[5].is_empty()) + " " +
        godot::String::num_int64(this->raycast_result[6].is_empty()) + " " +
        godot::String::num_int64(this->raycast_result[7].is_empty()) + " " +
        godot::String::num_int64(this->raycast_result[8].is_empty()) + " " +
        godot::String::num_int64(this->raycast_result[9].is_empty()) + " " +
        godot::String::num_int64(this->raycast_result[10].is_empty()) + " " +
        godot::String::num_int64(this->raycast_result[11].is_empty()) + " " +
        godot::String::num_int64(this->raycast_result[12].is_empty())
        );
    }
}

void enemy_interface::track_player_via_rotation(){
    if(this->horizontal_angle_diff_camera < this->horizontal_tracking_adjust_offset){this->bool_rotate_mech_right = true;}
    else {this->bool_rotate_mech_right = false;}
    if (this->horizontal_angle_diff_camera > this->horizontal_tracking_adjust_offset) {this->bool_rotate_mech_left = true;}
    else {this->bool_rotate_mech_left = false;}

    if(this->vertical_angle_diff_camera < this->vertical_tracking_adjust_offset){this->bool_activate_look_down = true;}
    else {this->bool_activate_look_down = false;}
    if (this->vertical_angle_diff_camera > this->vertical_tracking_adjust_offset) {this->bool_activate_look_up = true;}
    else {this->bool_activate_look_up = false;}

    //0000000000000000000000000000
    //activate_look_up makes the enemy look down and vice verse i have no idea why possibky a bug in the movement module that only applies to the enemy-
    //-im not touching the movement logic atp hope its an isolated bug
    if(this->bool_activate_look_down && 1){
        this->mech_movement_module_ptr->activate_look_up();
        this->bool_activate_look_up = false;
    }
    if(this->bool_activate_look_up && 1){
        this->mech_movement_module_ptr->activate_look_down();
        this->bool_activate_look_down = false;
    }
}


void enemy_interface::_ready(){
    this->mech_movement_module_ptr = this->get_node<Mech_Movement>("mech_root");
    this->mode_debug_mesh_ptr = this->get_node<godot::MeshInstance3D>("mech_root/mode_debug_mesh");
    this->camera_ptr = this->get_node<godot::Camera3D>("mech_root/camera_pivot/SpringArm3D/Camera3D");

    if(this->mech_movement_module_ptr){
        godot::UtilityFunctions::print("mech module loaded by enemy interface");

        uint32_t layer = PROJECTILE_LAYER;
        uint32_t mask = WALL_LAYER | PLAYER_LAYER;
        this->mech_movement_module_ptr->pass_down_projectile_mask_and_layer(layer, mask);

        this->mech_movement_module_ptr->set_collision_layer(ENEMY_LAYER);
        this->mech_movement_module_ptr->set_collision_mask(WALL_LAYER | PLAYER_LAYER);
    }
    else
        godot::UtilityFunctions::print("mech module NOT loaded by enemy interface");

    if(this->camera_ptr){
        godot::UtilityFunctions::print("camera node loaded by enemy interface");
        //this->camera_ptr->clear_current();
    }
    else
        godot::UtilityFunctions::print("camera node NOT loaded by enemy interface");

    if(this->mode_debug_mesh_ptr){
        godot::UtilityFunctions::print("debug mesh loaded by enemy interface");
    }
    else
        godot::UtilityFunctions::print("debug mesh NOT loaded by enemy interface");
}

uint64_t enemy_interface::get_collision_id_for_comparision(){
    return this->mech_movement_module_ptr->get_instance_id();
}

int enemy_interface::get_and_update_health(int update){
    this->mech_movement_module_ptr->set_health(update);
    return this->mech_movement_module_ptr->get_health();
}