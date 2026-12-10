#include "player_interface.h"
#include "mech_movement.h"
#include "collision_layers_and_masks.h"

#include <godot_cpp/classes/input.hpp>

#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/method_bind.hpp>
#include <godot_cpp/classes/engine.hpp>

player_interface::player_interface(){}
player_interface::~player_interface(){}

void player_interface::_bind_methods(){
    ADD_SIGNAL(godot::MethodInfo("send_player_radar_ping", godot::PropertyInfo(godot::Variant::VECTOR3, "position")));
}

void player_interface::_process(double delta){}
void player_interface::_physics_process(double delta){
    if(godot::Engine::get_singleton()->is_editor_hint()){
        return;
    }

    godot::Input *input = godot::Input::get_singleton();

    if(input->is_action_pressed("look_up")){this->mech_movement_module_ptr->activate_look_up();}
    if(input->is_action_pressed("look_down")){this->mech_movement_module_ptr->activate_look_down();}
    if(input->is_action_just_pressed("lock_horizontal_rotation")){this->mech_movement_module_ptr->activate_lock_horizontal_rotation();}
    if(input->is_action_pressed("rotate_mech_right")){this->mech_movement_module_ptr->activate_rotate_mech_right();}
    if(input->is_action_pressed("rotate_mech_left")){this->mech_movement_module_ptr->activate_rotate_mech_left();}
    if(input->is_action_pressed("move_mech_forward")){this->mech_movement_module_ptr->activate_move_mech_forward();}
    if(input->is_action_pressed("move_mech_back")){this->mech_movement_module_ptr->activate_move_mech_back();}
    if(input->is_action_pressed("move_mech_right")){this->mech_movement_module_ptr->activate_move_mech_right();}
    if(input->is_action_pressed("move_mech_left")){this->mech_movement_module_ptr->activate_move_mech_left();}
    if(input->is_action_pressed("activate_thrust")){this->mech_movement_module_ptr->activate_activate_thrust();}
    else{this->mech_movement_module_ptr->deactivate_activate_thrust();}
    if(input->is_action_pressed("fire_light_weapon")){this->mech_movement_module_ptr->activate_fire_light_weapon();}

    this->radar_ping_timer += delta;
    if(this->radar_ping_timer >= this->radar_ping_timer_max/30.0f){
        //godot::UtilityFunctions::print("signal emmision test");
        this->emit_signal("send_player_radar_ping", this->mech_movement_module_ptr->get_global_position());
        this->radar_ping_timer = 0.0f;
    }
}

void player_interface::_ready(){
    this->mech_movement_module_ptr = this->get_node<Mech_Movement>("mech_root");
    this->camera_ptr = this->get_node<godot::Camera3D>("mech_root/camera_pivot/SpringArm3D/Camera3D");

    if(this->mech_movement_module_ptr){
        godot::UtilityFunctions::print("mech module loaded by player interface");

        //passing the player bullet mask and layer info
        uint32_t layer = PROJECTILE_LAYER;
        uint32_t mask = WALL_LAYER | ENEMY_LAYER;
        this->mech_movement_module_ptr->pass_down_projectile_mask_and_layer(layer, mask);

        this->mech_movement_module_ptr->set_collision_layer(PLAYER_LAYER);
        this->mech_movement_module_ptr->set_collision_mask(WALL_LAYER | ENEMY_LAYER);
    }
    else
        godot::UtilityFunctions::print("mech module NOT loaded by player interface");

    if(this->camera_ptr){
        godot::UtilityFunctions::print("camera node loaded by player interface");
        this->camera_ptr->clear_current();
    }
    else
        godot::UtilityFunctions::print("camera node NOT loaded by player interface");
}

uint64_t player_interface::get_collision_id_for_comparision(){
    return this->mech_movement_module_ptr->get_instance_id();
}

int player_interface::get_and_update_health(int update){
    this->mech_movement_module_ptr->set_health(update);
    return this->mech_movement_module_ptr->get_health();
}