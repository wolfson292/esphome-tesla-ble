#pragma once

#include <memory>
#include <map>
#include <string>
#include <functional>
#include <esphome/components/ble_client/ble_client.h>
#include <esphome/components/esp32_ble_tracker/esp32_ble_tracker.h>
#include <esphome/components/binary_sensor/binary_sensor.h>
#include <esphome/components/sensor/sensor.h>
#include <esphome/components/text_sensor/text_sensor.h>
#include <esphome/components/button/button.h>
#include <esphome/components/switch/switch.h>
#include <esphome/components/number/number.h>
#include <esphome/components/select/select.h>
#include <esphome/components/lock/lock.h>
#include <esphome/components/cover/cover.h>
#include <esphome/components/climate/climate.h>
#include <esphome/core/component.h>
#include <esphome/core/automation.h>

#include "ble_adapter_impl.h"
#include "storage_adapter_impl.h"
#include <vehicle.h>
#include "vehicle_state_manager.h"

namespace esphome {
namespace tesla_ble_vehicle {

namespace espbt = esphome::esp32_ble_tracker;

static const char *const TAG = "tesla_ble_vehicle";

// Tesla BLE service UUIDs
static const char *const SERVICE_UUID = "00000211-b2d1-43f0-9b88-960cebf8b91e";
static const char *const READ_UUID = "00000213-b2d1-43f0-9b88-960cebf8b91e";
static const char *const WRITE_UUID = "00000212-b2d1-43f0-9b88-960cebf8b91e";

/**
 * @brief Main Tesla BLE Vehicle component
 * 
 * This is the main component that coordinates all Tesla BLE operations.
 * It uses specialized managers for different aspects of the communication.
 * 
 * Sensor registration is done via generic methods:
 *   - set_binary_sensor(id, sensor)
 *   - set_sensor(id, sensor)
 *   - set_text_sensor(id, sensor)
 * 
 * This allows adding new sensors purely in Python without C++ changes.
 */
class TeslaBLEVehicle : public PollingComponent, public ble_client::BLEClientNode {
public:
    TeslaBLEVehicle();
    ~TeslaBLEVehicle() = default;

    // ESPHome component lifecycle
    void setup() override;
    void loop() override;
    void update() override;
    void dump_config() override;

    // BLE event handling
    void gattc_event_handler(esp_gattc_cb_event_t event, esp_gatt_if_t gattc_if,
                           esp_ble_gattc_cb_param_t *param) override;

    // ==========================================================================
    // Configuration setters
    // ==========================================================================
    void set_vin(const char *vin);
    void set_role(const std::string &role);
    void set_charging_amps_max(int amps_max);
    // NVS namespace for this vehicle's persisted keys/session state.
    // Must be unique per vehicle when one device manages multiple vehicles.
    void set_storage_namespace(const char *nvs_namespace);

    // PINs/passwords for security commands (supplied via config/secrets).
    void set_valet_pin(const char *pin) { valet_pin_ = pin ? pin : ""; }
    void set_pin_to_drive_pin(const char *pin) { pin_to_drive_pin_ = pin ? pin : ""; }
    void set_speed_limit_pin(const char *pin) { speed_limit_pin_ = pin ? pin : ""; }
    void set_parental_pin(const char *pin) { parental_pin_ = pin ? pin : ""; }
    
    // Polling interval setters
    void set_vcsec_poll_interval(uint32_t interval_ms);
    void set_infotainment_poll_interval_awake(uint32_t interval_ms);
    void set_infotainment_poll_interval_active(uint32_t interval_ms);
    void set_infotainment_sleep_timeout(uint32_t interval_ms);

    // ==========================================================================
    // Generic sensor setters - delegates to state manager
    // These are the primary interface for Python codegen
    // ==========================================================================
    void set_binary_sensor(const std::string& id, binary_sensor::BinarySensor* sensor);
    void set_sensor(const std::string& id, sensor::Sensor* sensor);
    void set_text_sensor(const std::string& id, text_sensor::TextSensor* sensor);

    // ==========================================================================
    // Control setters (switches and numbers need special handling)
    // ==========================================================================
    void set_charging_switch(switch_::Switch *sw);
    void set_steering_wheel_heat_switch(switch_::Switch *sw);
    void set_sentry_mode_switch(switch_::Switch *sw);
    void set_charging_amps_number(number::Number *number);
    void set_charging_limit_number(number::Number *number);

    // ==========================================================================
    // Lock, Cover, and Climate setters
    // ==========================================================================
    void set_doors_lock(lock::Lock *lck);
    void set_charge_port_latch_lock(lock::Lock *lck);
    void set_trunk_cover(cover::Cover *cvr);
    void set_frunk_cover(cover::Cover *cvr);
    void set_windows_cover(cover::Cover *cvr);
    void set_charge_port_door_cover(cover::Cover *cvr);
    void set_climate(climate::Climate *clm);

    // ==========================================================================
    // Button setters
    // ==========================================================================
    void set_wake_button(button::Button *button);
    void set_pair_button(button::Button *button);
    void set_regenerate_key_button(button::Button *button);
    void set_force_update_button(button::Button *button);

    // ==========================================================================
    // Public vehicle actions
    // ==========================================================================
    int wake_vehicle();
    int start_pairing();
    int regenerate_key();
    void force_update();

    // Vehicle control actions
    int set_charging_state(bool charging);
    int set_charging_amps(int amps);
    int set_charging_limit(int limit);
    
    // Closure controls (VCSEC)
    void lock_vehicle();
    void unlock_vehicle();
    void open_trunk();
    void close_trunk();
    void open_frunk();
    void open_charge_port();
    void close_charge_port();
    void unlock_charge_port();
    void unlatch_driver_door();
    
    // HVAC controls (Infotainment)
    void set_climate_on(bool enable);
    void set_climate_temp(float temp);
    void set_climate_keeper(int mode);  // 0=Off, 1=On, 2=Dog, 3=Camp
    void set_bioweapon_mode(bool enable);
    void set_preconditioning_max(bool enable);  // Defrost
    void set_steering_wheel_heat(bool enable);
    
    // Vehicle controls (Infotainment)
    void flash_lights();
    void honk_horn();
    void set_sentry_mode(bool enable);
    void vent_windows();
    void close_windows();

    // Seat comfort (Infotainment). position/level use the library's proto tags.
    void set_seat_heater(int seat_position_tag, int level);  // level 0=Off,1=Low,2=Med,3=High
    void set_seat_cooler(int seat_position, int level);      // level 0=Off,1=Low,2=Med,3=High
    void set_auto_seat_climate(int seat_position, bool enable);

    // Sunroof (Infotainment). action 0=vent, 1=close, 2=open
    void control_sunroof(int action);

    // Security controls (Infotainment) - use configured PINs
    void set_valet_mode(bool enable);
    void set_pin_to_drive_enabled(bool enable);
    void set_speed_limit_active(bool enable);
    void set_speed_limit_mph(float mph);
    void set_parental_controls_active(bool enable);
    void set_parental_controls_speed_limit(float mph);
    
    // Command tracking sensors
    void set_last_command_text_sensor(text_sensor::TextSensor *sensor) { last_command_sensor_ = sensor; }

    // Manager accessors
    VehicleStateManager* get_state_manager() const { return state_manager_.get(); }
    
    // BLE connection state
    bool is_connected() const { return node_state == espbt::ClientState::ESTABLISHED; }
    uint16_t get_read_handle() const { return read_handle_; }
    uint16_t get_write_handle() const { return write_handle_; }

private:
    // Initialization helpers
    void initialize_managers();
    void initialize_ble_uuids();
    void configure_pending_sensors();
    void setup_button_callbacks();

    // Connection handlers
    void handle_connection_established();
    void handle_connection_lost();

    // Adapters & Managers
    std::shared_ptr<BleAdapterImpl> ble_adapter_;
    std::shared_ptr<StorageAdapterImpl> storage_adapter_;
    std::shared_ptr<::TeslaBLE::Vehicle> vehicle_;
    std::unique_ptr<VehicleStateManager> state_manager_;

    // Configuration
    std::string vin_;
    std::string role_;
    // NVS namespace for persisted key material / session state (default
    // "storage" preserves single-vehicle backward compatibility).
    std::string storage_namespace_{"storage"};

    // PINs/passwords for security commands (from config/secrets).
    std::string valet_pin_;
    std::string pin_to_drive_pin_;
    std::string speed_limit_pin_;
    std::string parental_pin_;
    
    // Polling intervals
    uint32_t vcsec_poll_interval_{10000};
    uint32_t infotainment_poll_interval_awake_{30000};
    uint32_t infotainment_poll_interval_active_{10000};
    uint32_t infotainment_sleep_timeout_{660000};
    
    // Polling state
    uint32_t last_vcsec_poll_{0};
    uint32_t last_infotainment_poll_{0};
    uint32_t last_awake_idle_start_{0};
    bool boot_wake_done_{false};

    // BLE state
    espbt::ESPBTUUID service_uuid_;
    espbt::ESPBTUUID read_uuid_;
    espbt::ESPBTUUID write_uuid_;
    uint16_t read_handle_{0};
    uint16_t write_handle_{0};

    // ==========================================================================
    // Pending sensors (stored before state manager is initialized)
    // ==========================================================================
    std::map<std::string, binary_sensor::BinarySensor*> pending_binary_sensors_;
    std::map<std::string, sensor::Sensor*> pending_sensors_;
    std::map<std::string, text_sensor::TextSensor*> pending_text_sensors_;
    
    // Pending switches
    switch_::Switch *pending_charging_switch_{nullptr};
    switch_::Switch *pending_steering_wheel_heat_switch_{nullptr};
    switch_::Switch *pending_sentry_mode_switch_{nullptr};
    
    // Pending numbers
    number::Number *pending_charging_amps_number_{nullptr};
    number::Number *pending_charging_limit_number_{nullptr};
    
    // Pending locks
    lock::Lock *pending_doors_lock_{nullptr};
    lock::Lock *pending_charge_port_latch_lock_{nullptr};
    
    // Pending covers
    cover::Cover *pending_trunk_cover_{nullptr};
    cover::Cover *pending_frunk_cover_{nullptr};
    cover::Cover *pending_windows_cover_{nullptr};
    cover::Cover *pending_charge_port_door_cover_{nullptr};
    
    // Pending climate
    climate::Climate *pending_climate_{nullptr};
    
    std::string last_rx_hex_;

    // Configured max (stored before state_manager is initialized)
    int configured_charging_amps_max_{32};

    // Command tracking
    void handle_command_result(TeslaBLE::OperationResult result);
    void send_command_with_tracking(
        UniversalMessage_Domain domain,
        const std::string &name,
        std::function<int(TeslaBLE::Client *, uint8_t *, size_t *)> builder,
        TeslaBLE::WakePolicy wake_policy = TeslaBLE::WakePolicy::WAKE_IF_NEEDED);

    text_sensor::TextSensor *last_command_sensor_{nullptr};
    std::string last_command_name_;

    // Friends
    friend class VehicleStateManager;
};

// =============================================================================
// Generic Tesla Button - use DEFINE_TESLA_BUTTON macro for each button type
// =============================================================================

/**
 * @brief Generic Tesla button base that calls a parent method on press
 * 
 * Each button type is defined using the DEFINE_TESLA_BUTTON macro below.
 * This eliminates boilerplate and makes adding new buttons trivial.
 */
class TeslaButtonBase : public button::Button {
public:
    void set_parent(TeslaBLEVehicle *parent) { parent_ = parent; }
protected:
    TeslaBLEVehicle *parent_{nullptr};
};

// Macro to define a Tesla button that calls a specific parent method
#define DEFINE_TESLA_BUTTON(ClassName, ParentMethod) \
    class ClassName : public TeslaButtonBase { \
    protected: \
        void press_action() override { if (parent_) parent_->ParentMethod(); } \
    };

// Define all button types using the macro
DEFINE_TESLA_BUTTON(TeslaWakeButton, wake_vehicle)
DEFINE_TESLA_BUTTON(TeslaPairButton, start_pairing)
DEFINE_TESLA_BUTTON(TeslaRegenerateKeyButton, regenerate_key)
DEFINE_TESLA_BUTTON(TeslaForceUpdateButton, force_update)
DEFINE_TESLA_BUTTON(TeslaFlashLightsButton, flash_lights)
DEFINE_TESLA_BUTTON(TeslaHonkHornButton, honk_horn)
DEFINE_TESLA_BUTTON(TeslaUnlatchDriverDoorButton, unlatch_driver_door)

// =============================================================================
// Generic Tesla Switch - use DEFINE_TESLA_SWITCH macro for each switch type
// =============================================================================

/**
 * @brief Generic Tesla switch base that calls a parent method on state change
 * 
 * Each switch type is defined using the DEFINE_TESLA_SWITCH macro below.
 * The macro generates a switch that calls parent->Method(state) and publishes state.
 */
class TeslaSwitchBase : public switch_::Switch {
public:
    void set_parent(TeslaBLEVehicle *parent) { parent_ = parent; }
protected:
    TeslaBLEVehicle *parent_{nullptr};
};

// Macro to define a Tesla switch that calls a specific parent method with bool state
#define DEFINE_TESLA_SWITCH(ClassName, ParentMethod) \
    class ClassName : public TeslaSwitchBase { \
    protected: \
        void write_state(bool state) override { \
            if (parent_) { parent_->ParentMethod(state); publish_state(state); } \
        } \
    };

// Define all switch types using the macro
DEFINE_TESLA_SWITCH(TeslaChargingSwitch, set_charging_state)
DEFINE_TESLA_SWITCH(TeslaSteeringWheelHeatSwitch, set_steering_wheel_heat)
DEFINE_TESLA_SWITCH(TeslaSentryModeSwitch, set_sentry_mode)
// Security controls (each uses a configured PIN internally)
DEFINE_TESLA_SWITCH(TeslaValetModeSwitch, set_valet_mode)
DEFINE_TESLA_SWITCH(TeslaPinToDriveSwitch, set_pin_to_drive_enabled)
DEFINE_TESLA_SWITCH(TeslaSpeedLimitSwitch, set_speed_limit_active)
DEFINE_TESLA_SWITCH(TeslaParentalControlsSwitch, set_parental_controls_active)

// Auto seat climate switch - carries which seat it controls
class TeslaAutoSeatClimateSwitch : public TeslaSwitchBase {
public:
    void set_seat_position(int seat_position) { seat_position_ = seat_position; }
protected:
    int seat_position_{0};
    void write_state(bool state) override {
        if (parent_) { parent_->set_auto_seat_climate(seat_position_, state); publish_state(state); }
    }
};

// =============================================================================
// Select classes - seat heater / cooler levels (Off/Low/Med/High)
// =============================================================================

class TeslaSelectBase : public select::Select {
public:
    void set_parent(TeslaBLEVehicle *parent) { parent_ = parent; }
    void set_seat_position(int seat_position) { seat_position_ = seat_position; }
protected:
    TeslaBLEVehicle *parent_{nullptr};
    int seat_position_{0};
    // Map the selected option to a 0..3 level (Off/Low/Med/High).
    int level_from_option_(const std::string &value) const {
        auto idx = this->index_of(value);
        return idx.has_value() ? static_cast<int>(idx.value()) : 0;
    }
};

class TeslaSeatHeaterSelect : public TeslaSelectBase {
protected:
    void control(const std::string &value) override;
};

class TeslaSeatCoolerSelect : public TeslaSelectBase {
protected:
    void control(const std::string &value) override;
};

class TeslaChargingAmpsNumber : public number::Number {
public:
    void set_parent(TeslaBLEVehicle *parent) { parent_ = parent; }
protected:
    void control(float value) override;
    TeslaBLEVehicle *parent_{nullptr};
};

class TeslaChargingLimitNumber : public number::Number {
public:
    void set_parent(TeslaBLEVehicle *parent) { parent_ = parent; }
protected:
    void control(float value) override;
    TeslaBLEVehicle *parent_{nullptr};
};

class TeslaSpeedLimitNumber : public number::Number {
public:
    void set_parent(TeslaBLEVehicle *parent) { parent_ = parent; }
protected:
    void control(float value) override;
    TeslaBLEVehicle *parent_{nullptr};
};

class TeslaParentalSpeedLimitNumber : public number::Number {
public:
    void set_parent(TeslaBLEVehicle *parent) { parent_ = parent; }
protected:
    void control(float value) override;
    TeslaBLEVehicle *parent_{nullptr};
};

// =============================================================================
// Lock classes - combined sensor + control for doors and charge port
// =============================================================================

class TeslaLockBase : public lock::Lock {
public:
    void set_parent(TeslaBLEVehicle *parent) { parent_ = parent; }
protected:
    TeslaBLEVehicle *parent_{nullptr};
};

class TeslaDoorsLock : public TeslaLockBase {
protected:
    void control(const lock::LockCall &call) override;
};

class TeslaChargePortLatchLock : public TeslaLockBase {
protected:
    void control(const lock::LockCall &call) override;
};

// =============================================================================
// Cover classes - combined sensor + control for trunk, frunk, windows
// =============================================================================

class TeslaCoverBase : public cover::Cover {
public:
    void set_parent(TeslaBLEVehicle *parent) { parent_ = parent; }
    cover::CoverTraits get_traits() override;
protected:
    TeslaBLEVehicle *parent_{nullptr};
};

class TeslaTrunkCover : public TeslaCoverBase {
protected:
    void control(const cover::CoverCall &call) override;
};

class TeslaFrunkCover : public TeslaCoverBase {
protected:
    void control(const cover::CoverCall &call) override;
};

class TeslaWindowsCover : public TeslaCoverBase {
protected:
    void control(const cover::CoverCall &call) override;
};

class TeslaChargePortDoorCover : public TeslaCoverBase {
protected:
    void control(const cover::CoverCall &call) override;
};

// Sunroof: OPEN -> open, CLOSE -> close, STOP -> vent
class TeslaSunroofCover : public TeslaCoverBase {
public:
    cover::CoverTraits get_traits() override;
protected:
    void control(const cover::CoverCall &call) override;
};

// =============================================================================
// Climate class - HVAC control with temperature
// =============================================================================

class TeslaClimate : public climate::Climate {
public:
    TeslaClimate();
    void set_parent(TeslaBLEVehicle *parent) { parent_ = parent; }
    climate::ClimateTraits traits() override;
    void control(const climate::ClimateCall &call) override;
    
    // Called by state manager to update current state
    void update_state(bool is_on, float current_temp, float target_temp);
    
protected:
    TeslaBLEVehicle *parent_{nullptr};
};

// =============================================================================
// Action classes for automation
// =============================================================================

template<typename... Ts> class WakeAction : public Action<Ts...> {
public:
    WakeAction(TeslaBLEVehicle *parent) : parent_(parent) {}
    void play(Ts... x) override { parent_->wake_vehicle(); }
protected:
    TeslaBLEVehicle *parent_;
};

template<typename... Ts> class PairAction : public Action<Ts...> {
public:
    PairAction(TeslaBLEVehicle *parent) : parent_(parent) {}
    void play(Ts... x) override { parent_->start_pairing(); }
protected:
    TeslaBLEVehicle *parent_;
};

template<typename... Ts> class RegenerateKeyAction : public Action<Ts...> {
public:
    RegenerateKeyAction(TeslaBLEVehicle *parent) : parent_(parent) {}
    void play(Ts... x) override { parent_->regenerate_key(); }
protected:
    TeslaBLEVehicle *parent_;
};

template<typename... Ts> class ForceUpdateAction : public Action<Ts...> {
public:
    ForceUpdateAction(TeslaBLEVehicle *parent) : parent_(parent) {}
    void play(Ts... x) override { parent_->force_update(); }
protected:
    TeslaBLEVehicle *parent_;
};

template<typename... Ts> class SetChargingAction : public Action<Ts...> {
public:
    SetChargingAction(TeslaBLEVehicle *parent) : parent_(parent) {}
    void set_state(esphome::TemplatableValue<bool, Ts...> state) { state_ = state; }
    void play(Ts... x) override {
        bool state = state_.value(x...);
        parent_->set_charging_state(state);
    }
protected:
    TeslaBLEVehicle *parent_;
    esphome::TemplatableValue<bool, Ts...> state_;
};

template<typename... Ts> class SetChargingAmpsAction : public Action<Ts...> {
public:
    SetChargingAmpsAction(TeslaBLEVehicle *parent) : parent_(parent) {}
    void set_amps(esphome::TemplatableValue<int, Ts...> amps) { amps_ = amps; }
    void play(Ts... x) override {
        int amps = amps_.value(x...);
        parent_->set_charging_amps(amps);
    }
protected:
    TeslaBLEVehicle *parent_;
    esphome::TemplatableValue<int, Ts...> amps_;
};

template<typename... Ts> class SetChargingLimitAction : public Action<Ts...> {
public:
    SetChargingLimitAction(TeslaBLEVehicle *parent) : parent_(parent) {}
    void set_limit(esphome::TemplatableValue<int, Ts...> limit) { limit_ = limit; }
    void play(Ts... x) override {
        int limit = limit_.value(x...);
        parent_->set_charging_limit(limit);
    }
protected:
    TeslaBLEVehicle *parent_;
    esphome::TemplatableValue<int, Ts...> limit_;
};

} // namespace tesla_ble_vehicle
} // namespace esphome
