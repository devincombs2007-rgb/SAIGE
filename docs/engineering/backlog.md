# Backlog (dependency-ordered; top of each group first)

## Ranked backlog — the single list (owner directive 7209812710; updated 2026-12-02)

Order: P0 correctness and integration, then the foundations the rest depends on, then P1 realism, P2 advanced fidelity, P3 scale.
Everything below this section is the detailed record per area; when the two disagree, this list wins. Software Vulkan results are
correctness evidence only; no item here is "done" for performance or physical GPUs without a physical-GPU run (#9).

**Waiting on the owner (nothing in the engineering order depends on them)**
- Review of `claude/integration-unified-candidate` as the integration baseline (audit section 7.5); merging to `main` is the owner's.
- A Windows lavapipe CI lane (`claude/windows-vulkan-ci`) needs a third-party Mesa binary; approve or decline the dependency.
- Releases (`release/0.1.0-preview.1`, `0.2.0-rc.1` notes), permanent Jolt adoption, any spend or new infrastructure.

**P0 — correctness and integration**
1. SSR validation (task #122): director findings A1–A4 and the pan/cut gate measured at 34.74 dB against its 35 dB threshold; then a gate on real renders, not only the independent harness.
2. Audit items still open (audit section 5): acceptance criteria of the 12 open issues against the code, a module-by-module inventory with its tests and last CI result, mutation coverage of modules older than this session, the defect-register rows not yet mapped.
3. Showcase 04 defect register, remaining P0 rows (lane graph and crosswalks, curb transitions, stair headroom and railings, interior reachability, winding, unidentified black props, mesh-level overlap) — in the engine and validators; the film stays as delivered.

**Foundations (the P1 work below depends on these)**
4. Clustered local-light assignment on the compute/indirect RHI, checked against the forward-loop oracle that ships on `claude/fidelity-dev`.
5. FrameView and per-pixel velocity (prerequisite of TAA, motion blur and reprojection-based SSR).
6. World Simulation 010 wired into the runtime (persistence, economy, NPC state on the live navigation and traffic); World Editor follow-ups: the validator bridge contract and material persistence in the project file.
7. Course benchmark on the capsule controller (replaces the superseded `character_motor` bench; task #11).
8. Asset library: Request 001 deliveries through the hardened acquisition tooling, licence and dependency checks per asset (never blocks engine work).

**P1 — foundational realism**
9. Lighting: headlights, brake and emergency lights, streetlights and interiors on the clustered path; shadow-cascade stability (diagnostic overlay and a consecutive-frame test first); exposure continuity; contact shadows.
10. Glass and reflections: alpha-blended glass with IBL, then SSR once item 1 passes.
11. Characters: foot slide and contact measured on the film's clips, foot placement wired, stepping turns, stairs, ragdoll recovery (tasks #81, #89, #95).
12. Vehicles: wheel, steering and suspension sync against the physics body, tire contact, weight transfer, vehicle-vehicle contact.
13. Runtime audio over miniaudio (task #94), physical interactions (task #97), camera collision and framing as engine capabilities.

**P2 — advanced fidelity**
14. Global illumination per the GI evaluation; vegetation with wind; weather; water (boats, wakes, foam, swimming; task #98); destruction of authored meshes; volumetrics.

**P3 — scale**
15. GPU-driven culling and instancing in the scene path, streaming budgets and persistent entity ids (task #99), geometry and texture LOD, population density — measured on a physical GPU.

## Post-Showcase-04 correction and advancement program (owner directive, 2026-11-26)

Showcase 04 is finished and is never remade; the next generation of the engine is what changes. Defects and their evidence: `docs/showcase/04-defect-register.md`. Order: P0 correctness, P1 foundational realism, P2 advanced fidelity, P3 scalability. Nothing here replaces the sections below; each item is also tracked in them.

* **P0 critical correctness.** Done: interior/facade coplanar surfaces, dropped walls, scenery overlapping the real road, parking-bay furniture, camera in foliage/awnings, tree leaves through buildings, unusable interiors, with the district validator (`district_validate`) and the visual regression (`alive_visual`, mutants caught). Next: lane graph and crosswalk validation, curb transitions, stair headroom and railings, interior reachability, wrong-winding detection, the unidentified black props, mesh-level overlap checks, the authored building kit (repetition and proportions), a frame-by-frame sweep of the master for defects nobody listed.
* **P1 foundational realism.** Local illumination first (point and spot lights on the RHI compute/indirect program: clustered assignment, then headlights, brake lights, emergency lights, streetlights, interiors; emissive is not light), stable shadow cascades (diagnostic overlay and a consecutive-frame stability test first), glass and reflections (IBL, alpha-blended glass), exposure continuity, contact shadows. Characters: measure foot slide and contact on the film's clips, wire foot placement, stepping turns, stairs, ragdoll recovery. Vehicles: measure wheel/steering/suspension sync against the physics body, tire contact, weight transfer, vehicle-vehicle collisions. Runtime audio, physical interactions. Cameras: collision, obstruction avoidance (`view_obstructed` is the start; make it an engine capability), chase cameras, framing checks.
* **P2 advanced fidelity.** Professional assets (licensed, LOD, instancing, streaming), global illumination and IBL, vegetation with wind, weather, water (boats, wakes, foam), destruction, advanced materials, volumetric smoke and atmosphere.
* **P3 scalability.** The RHI compute/indirect/instancing/culling program continues (`docs/rendering/`); streaming, memory budgets, geometry and texture LOD, population density. Software Vulkan results prove correctness; **only a physical GPU run is performance evidence**.
* **Quality infrastructure (alongside P0).** Permanent diagnostic render modes (wireframe, collision, navigation, normals, material ids, depth, cascade boundaries, caster visibility, overlap, foot and wheel contacts, vehicle paths, NPC targets, light contributions) and visual regression (consecutive-frame stability, shadow stability, geometry visibility, camera and character movement, simulation-to-render sync, lighting transitions). Started: `--disable`, `--check-camera`, `SAIGE_ALIVE_*` switches, the visual cases.
* **Incident realism (for Gemini's world simulation, Build 010 stays an experimental baseline and is not integrated blindly).** Incidents resolved by completed activities, not elapsed time: responders exiting, assessment, treatment, road closure and diversion, fire suppression, tow dispatch and physical recovery.

## Defects and debt

* Barrel stack prop is non-solid (multi-piece model); give it a compound hull.
* The unlit window material is a flat dark glass; lit windows have no interior and light nothing around them.
* Wheel-of-a-wagon aliasing at 30 fps; add temporal supersampling (average sub-frames) to the offline capture path before any further film.
* CI asset restoration (done; run 605 passed on all three jobs with `saige_animation_assets`, `animation_viewer_smoke` and `production_tools_python` running instead of skipping; only `horizon_props` still skips, it needs the Showcase 03 assets): the Graphics workflow installs the production tools' Python packages (so `production_tools_python` runs) and restores the humanoid assets with `tools/animation/fetch_humanoid_assets.py --no-cache` (download, archive and file SHA-256, retries; cached by the manifest hash and re-verified), so the real-asset animation tests and the viewer smoke test run in all three jobs instead of skipping. The CMU hashes come from raw.githubusercontent.com; the UAL archives from opengameart.org.

## Physics (22%)

0. **Checkpoint 9 (2026-11-25).** Jolt is the permanent dynamic physics dependency (v5.7.0, `docs/physics-backends.md`: the stacking change was a friction-model rewrite in v5.6.0, a tower gate pins it, minimum adapter version 5.4.0). Breakable objects (ENV-1 foundation, `include/saige/destruction.hpp`): authored pieces and links with force and torque limits, events for audio, debris and persistent damage; next: props with authored mass and surface for the Showcase, vehicle impacts against breakables (events from `VehicleImpact` into a link's load), a falling sign (hinge plus torque limit: the beam test is the template), detachable vehicle parts (links body-part with the body's damage record), damage stored in the project file, a debris particle system consuming `DebrisBurst`; `ENV-GAP-1`: a skinned, alpha-tested shadow caster does not exist (a skinned primitive with an alpha-tested material casts as if opaque).

1. Physical materials: table, vehicle tires and vehicle body contacts done (`docs/physics-materials.md`); character traction is done (`CapsuleInput::traction`, derived by the host from the surface under the feet: no change to what the controller reports); object restitution and friction are done as a reusable response (`contact_velocity`, not wired into Showcase 03); next is a Showcase world that builds a `SurfaceMap` from its surface enum (opt-in, since it changes the scripted drive).
2. Vehicle: done and opt-in (`docs/vehicle-dynamics.md`): brake pads and calipers stay on the hub in the Showcase 03 code (not re-rendered), differential, engine braking, slip-angle lateral tire with a controlled drift, persistent damage state with physical consequences and a versioned save format. Not done: tire slip-ratio and wheel-speed state, mesh deformation (not claimed), vehicle-vehicle contact. Earlier: tire load sensitivity and a handbrake are done (opt-in, `docs/physics-materials.md`). The powertrain (torque curve, automatic gearbox, rpm and gear published) is done too. Next: a differential, damage state, a controlled-drift test, engine braking.
3. Rigid-body stacking and joints: done behind `DynamicsWorld` with the optional Jolt v5.7.0 adapter (`docs/physics-backends.md`; gates pass on Linux and Windows). Buoyancy on dynamic bodies and the harness re-run on v5.7.0 are done (`docs/water.md`, `physics-backend-evaluation.md`). Next: two-way coupling of the character and the vehicle with dynamic bodies, vehicle-body collision with backend bodies, buoyancy for shapes other than boxes and off-centre mass, performance workloads (CPU, not GPU), cross-platform determinism measured with `JPH_CROSS_PLATFORM_DETERMINISTIC`. Permanent adoption is the owner's.
4. Water: done as a module (`docs/water.md`: Gerstner surface, dispersion by depth, buoyancy, drag, currents, stability) and measured at 1 to 100 bodies (distance-based cells, deterministic threads). Next: a host that spawns wakes and foam from `FloatingBody::wetted()`, swimming, a depth map for coastal shoaling, a time-varying wind. Destruction (fracture of authored meshes) is not started.

## Characters and animation (20%)

1. Done (`docs/animation-character.md`): humanoid map, BVH import and loop extraction, retargeting, locomotion state machine with stride-matched playback, ground and wall foot IK, capsule glue, real UAL and CMU assets.
2. Done: foot locking (`lock_planted_feet`): the retargeted capture cycles went from 10 to 27% to 0.1 to 4.8% of the speed. Lock, ground IK and the wall check are behind one call (`FootPlacement`). A pelvis correction for a lock that pulls a leg to its limit was measured and is not needed (worst miss 0.7 mm over the real cycles at 70 to 140% of their speed).
3. Replace CesiumMan in Showcase-class apps with the UAL rig and this controller (not Showcase 03: it stays as delivered). Done for a standalone course: `saige_anim_viewer` stages the UAL mesh through gfx_scene skinned staging and drives it with the capsule and the whole animation chain (`docs/animation-character.md`); wiring it into a Showcase-class app is the remaining step.
4. Strafing and turn in place: the CMU host is still unreachable, but the same capture files are on the raw host the project already uses, and 1,223 of them were scanned for turn-in-place and sidestep root motion; eight candidates were recorded in `tools/animation/assets.json` (`cmu_candidates`) and then reviewed by eye with `tools/animation/bvh_contact_sheet.py`: **none is usable** (five of the six 'turns in place' were the T-pose first frame of every CMU file turning into the first real pose, a yaw change of about 90 degrees that is not in the motion; the others are a bow with arm swings, a diagonal walk and a turn while walking). The scan was corrected (it skips the T-pose frame) and re-run over 1,222 clips: **no clean turn in place exists in it** (the one candidate, 141_18, is a gesture with raised hands) and one plausible sidestep, 78_29 (1.4 s, one step, recorded under `reviewed_candidates`). So strafing has one single-step source and turn in place has none: the procedural route (step the feet around a turn with the foot IK) or another licensed library is what is left; both are owner-or-design decisions. Procedural alternatives (stepping the feet around a turn with the foot IK) are not built. 4b. Ledge alignment (`ledge_alignment`, `find_ledge_scan`: square to an oblique face and to the stand distance from any heading that sees it, none of 12 starts overshoots) is done. Arm joint limits and body avoidance for hand IK, and a vehicle-entry reference sequence (`seat_entry.hpp`): done on a synthetic humanoid (next: the real UAL rig, exit, door closing, stepping). Done: root-motion actions (`action.hpp`, `CapsuleInput::drive`; roll and attack verified on the UAL clips). Next: strafing and turn in place (the UAL has no clips for them: procedural or mocap); crouch transitions, crouch jump and slide (crouch itself is done: capsule `crouch` input and the UAL crouch set with `StanceBlend`); aligning the character to the ledge before a climb (the vertical action and `find_ledge` are done), vaulting, a climb with a hang (additive layers are done: `blend_additive`); an action heading change when a clip needs it; strafing and turn in place need an asset source (neither UAL nor UAL 2 has them; the CMU host is not reachable from this session's network); a vehicle-entry sequence that combines hand IK, an action and a door (hand IK `reach_hand`, upper-body layering and look-at are done); joint limits for the arm; a second jump.
5. Ragdoll and motor-driven animation: foundations done (`docs/ragdoll.md`: anatomical ragdoll, momentum-continuous start, recovery blend, joint motors, ankle strategy). The skeleton glue exists (`ragdoll_glue.hpp`, tested on the synthetic rig). Next: a transition test on the real UAL rig, get-up animations by `lying_face_up`, stepping recovery, hands, per-joint torque limits, impact-reactive behaviours (the Euphoria direction), vehicle entry and exit with the real rig, strafing and turn-in-place from the reviewed CMU candidates, smooth crouch transitions.
6. A speed ladder agreed with the animator: the UAL has a walk at 1.05 m/s and a sprint at 8.96 m/s and no jog; add a jog and check the capsule's walk and sprint speeds against the cycles.

## Core architecture (21%)

1. CPU baselines of the vehicle, character and water steps are recorded (`baselines.md`); the Showcase 03 replay under the perf instrumentation (#68) and memory baselines are not, and are needed before changing entity storage or threading.
2. Project and asset format versioning with migrations.

## Assets and tools (13%)

1. `catalog validate` in CI; license matrix check.
2. Windows bootstrap and qualification scripts.
3. Toolchain and dependency audit: done as `tools/audit` (offline; policy in `policy.json`). Next: run it in CI and on the Windows machine, and record the result per release candidate.

## World simulation and AI (10%), graphics (7%), audio (7%)

* Navigation over streamed cells and pedestrian agents: done as a lattice (`docs/navigation.md`). Next: a hierarchical level and cost fields (roads), off-mesh links, schedules, traffic.
* Quality presets; point lights; capability-gated RT and upscalers.
* Production audio runtime evaluated against the miniaudio proof of concept. The simulation side is done and backend-independent (`include/saige/audio_model.hpp`: engine loop pitches and equal-power crossfade from the published rpm and throttle with inertial smoothing; impact category, gain and pitch from the materials and the collision energy); choosing and integrating the runtime itself is not.

## Automation

* A bounded, single-writer, checkpointed scheduled engineering run (see `agent-handoff.md`). Not enabled until configured and verified.
