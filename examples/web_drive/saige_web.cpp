// SAIGE Web Drive: a WebAssembly bridge from the engine's own vehicle and collision code to a browser game.
//
// What runs here is the engine, unmodified: saige::StaticCollision (the broadphase and queries), saige::Vehicle (the rigid-body raycast car with
// the powertrain, slip-angle tires, surfaces and persistent damage) and their dependencies, compiled for wasm32. The browser side (index.html)
// owns rendering, input and sound; it hands this module the level geometry and per-frame input and reads the vehicle state back.
//
// Exceptions. The wasm32 build has no unwinding, so a `throw` in the engine (an invalid input or a chassis outside the collision envelope) traps
// the instance. The host treats a trap as fatal for that instance: it re-instantiates the module, rebuilds the level and respawns the car.

#include "saige/physics_material.hpp"
#include "saige/static_collision.hpp"
#include "saige/vehicle.hpp"

#include <cstdint>
#include <cstdlib>
#include <memory>
#include <vector>

#define SAIGE_EXPORT(name) extern "C" __attribute__((export_name(#name)))

// No unwinder in this build: an exception aborts the instance (see above).
extern "C" void* __cxa_allocate_exception(std::size_t size) { return std::malloc(size); }
extern "C" void __cxa_free_exception(void* p) { std::free(p); }
extern "C" [[noreturn]] void __cxa_throw(void*, void*, void (*)(void*)) { __builtin_trap(); }

namespace {

std::unique_ptr<saige::StaticCollision> g_world;
std::unique_ptr<saige::SurfaceMap> g_surfaces;
std::unique_ptr<saige::Vehicle> g_car;
saige::QueryScratch g_scratch;
std::vector<float> g_scratch_in;

// The published state, read by the host as a Float32Array view (layout documented at write_state).
float g_state[96];
float g_impact_energy = 0.0f;
float g_impact_speed = 0.0f;
int g_impact_count = 0;

saige::VehicleConfig make_config() {
    saige::VehicleConfig c;
    c.powertrain.enabled = true;
    c.powertrain.engine_brake = 60.0f;
    c.slip_angle_lateral = true;
    c.tire_load_sensitivity = 0.15f;
    c.differential = saige::VehicleDifferential::LimitedSlip;
    c.damage.enabled = true;
    c.damage.energy_capacity = 260000.0f;  // forgiving: a game, not a crash test
    c.handbrake_grip = 0.4f;
    return c;
}

void write_state() {
    const saige::VehicleState& s = g_car->state();
    const saige::VehicleDamageState& d = g_car->damage();
    float* o = g_state;
    // 0..2 position, 3..6 orientation (x, y, z, w), 7..9 velocity, 10 forward speed, 11 yaw, 12 rpm, 13 gear, 14 wheels in contact
    o[0] = s.position.x; o[1] = s.position.y; o[2] = s.position.z;
    o[3] = s.orientation.x; o[4] = s.orientation.y; o[5] = s.orientation.z; o[6] = s.orientation.w;
    o[7] = s.velocity.x; o[8] = s.velocity.y; o[9] = s.velocity.z;
    o[10] = s.forward_speed; o[11] = s.yaw; o[12] = s.engine_rpm; o[13] = static_cast<float>(s.gear); o[14] = static_cast<float>(s.wheels_in_contact);
    // 16 + 8 * wheel: in contact, compression, steer angle, spin, slip angle, load, contact surface (or -1), unused
    for (int i = 0; i < 4; ++i) {
        const saige::VehicleWheelState& w = s.wheels[static_cast<std::size_t>(i)];
        float* p = o + 16 + 8 * i;
        p[0] = w.in_contact ? 1.0f : 0.0f;
        p[1] = w.compression;
        p[2] = w.steer_angle;
        p[3] = w.spin;
        p[4] = w.slip_angle;
        p[5] = w.load;
        p[6] = -1.0f;
        if (w.in_contact && g_world) {
            // The surface under the wheel, for tire sound and dust: the primitive the contact lies on.
            const saige::Vec3 from{w.contact_point.x, w.contact_point.y, w.contact_point.z + 0.05f};
            if (auto hit = g_world->raycast(from, {0.0f, 0.0f, -1.0f}, 0.2f, saige::RayMode::Surface)) p[6] = static_cast<float>(g_surfaces->at(hit->primitive));
        }
    }
    // 48..53 zone damage, 54..57 wheel damage, 58 engine damage
    for (int i = 0; i < 6; ++i) o[48 + i] = d.zone[static_cast<std::size_t>(i)];
    for (int i = 0; i < 4; ++i) o[54 + i] = d.wheel[static_cast<std::size_t>(i)];
    o[58] = d.engine;
    // 60 strongest impact energy since the last frame, 61 its approach speed, 62 impacts since the last frame
    o[60] = g_impact_energy; o[61] = g_impact_speed; o[62] = static_cast<float>(g_impact_count);
    // 64.. the chassis' axes: forward, left, up
    const auto axes = g_car->axes();
    for (int i = 0; i < 3; ++i) { o[64 + 3 * i] = axes[static_cast<std::size_t>(i)].x; o[65 + 3 * i] = axes[static_cast<std::size_t>(i)].y; o[66 + 3 * i] = axes[static_cast<std::size_t>(i)].z; }
    // 76.. half extents, wheel radius, suspension travel, wheel mounts (4 x 3)
    const saige::VehicleConfig& c = g_car->config();
    o[76] = c.half_extents.x; o[77] = c.half_extents.y; o[78] = c.half_extents.z; o[79] = c.wheel_radius; o[80] = c.suspension_travel;
    for (int i = 0; i < 4; ++i) { const auto& m = c.wheels[static_cast<std::size_t>(i)].mount; o[81 + 3 * i] = m.x; o[82 + 3 * i] = m.y; o[83 + 3 * i] = m.z; }
}

} // namespace

// A float buffer the host fills before world_build (boxes as min/max, then triangles as a/b/c, then one surface per primitive).
SAIGE_EXPORT(input_buffer) float* input_buffer(int floats) {
    g_scratch_in.assign(static_cast<std::size_t>(floats), 0.0f);
    return g_scratch_in.data();
}

SAIGE_EXPORT(state_buffer) float* state_buffer() { return g_state; }

// Builds the collision snapshot from the input buffer: `boxes` boxes (6 floats), then `triangles` triangles (9 floats), then one surface id per box and per triangle.
SAIGE_EXPORT(world_build) int world_build(int boxes, int triangles) {
    const float* f = g_scratch_in.data();
    std::vector<saige::Aabb> b(static_cast<std::size_t>(boxes));
    std::vector<saige::Triangle> t(static_cast<std::size_t>(triangles));
    for (auto& x : b) { x.min = {f[0], f[1], f[2]}; x.max = {f[3], f[4], f[5]}; f += 6; }
    for (auto& x : t) { x.a = {f[0], f[1], f[2]}; x.b = {f[3], f[4], f[5]}; x.c = {f[6], f[7], f[8]}; f += 9; }
    g_world = std::make_unique<saige::StaticCollision>(b, t);
    g_surfaces = std::make_unique<saige::SurfaceMap>(*g_world);
    for (int i = 0; i < boxes; ++i) g_surfaces->set({saige::StaticPrimitive::Kind::Box, static_cast<std::size_t>(i)}, static_cast<saige::Surface>(static_cast<int>(*f++)));
    for (int i = 0; i < triangles; ++i) g_surfaces->set({saige::StaticPrimitive::Kind::Triangle, static_cast<std::size_t>(i)}, static_cast<saige::Surface>(static_cast<int>(*f++)));
    return static_cast<int>(g_world->node_count());
}

SAIGE_EXPORT(car_spawn) void car_spawn(float x, float y, float z, float yaw) {
    g_car = std::make_unique<saige::Vehicle>(make_config(), saige::Vec3{x, y, z}, yaw);
    (void)g_car->take_impacts();
    g_impact_energy = g_impact_speed = 0.0f;
    g_impact_count = 0;
    write_state();
}

// Moves the car to a pose and keeps its damage (a reset to a checkpoint).
SAIGE_EXPORT(car_place) void car_place(float x, float y, float z, float yaw) {
    const saige::VehicleDamageState damage = g_car ? g_car->damage() : saige::VehicleDamageState{};
    g_car = std::make_unique<saige::Vehicle>(make_config(), saige::Vec3{x, y, z}, yaw);
    g_car->set_damage(damage);
    write_state();
}

SAIGE_EXPORT(car_repair) void car_repair() {
    if (g_car) g_car->repair();
    write_state();
}

SAIGE_EXPORT(car_step) void car_step(float throttle, float brake, float steer, float handbrake, float dt) {
    saige::VehicleInput in;
    in.throttle = throttle;
    in.brake = brake;
    in.steer = steer;
    in.handbrake = handbrake;
    g_car->step(in, dt, *g_world, g_scratch, g_surfaces.get());
    g_impact_energy = g_impact_speed = 0.0f;
    g_impact_count = 0;
    for (const saige::VehicleImpact& i : g_car->take_impacts()) {
        ++g_impact_count;
        if (i.energy > g_impact_energy) { g_impact_energy = i.energy; g_impact_speed = i.speed; }
    }
    write_state();
}

// A ray against the level (for the chase camera, so it does not go through walls). Returns the hit distance, or max_distance on a miss.
SAIGE_EXPORT(ray_distance) float ray_distance(float ox, float oy, float oz, float dx, float dy, float dz, float max_distance) {
    if (!g_world) return max_distance;
    auto hit = g_world->raycast({ox, oy, oz}, {dx, dy, dz}, max_distance, saige::RayMode::Surface);
    return hit ? static_cast<float>(hit->distance) : max_distance;
}
