# OllieEngine — Project Status

*Last updated: 23 December 2026 — written for the commit "Add spatial audio with miniaudio and player sound effects". Per-lesson recaps and quizzes now live in a local, git-ignored `lessons/` folder; this file keeps the project-level picture and the review list.*

This file is meant to be the fast-context doc for OllieEngine: what the engine currently does, how it's put together, and what was just changed — so a new chat (or a future you) can pick up the project without re-reading the whole codebase. Update it each time you commit: move today's "Latest Work" into the Commit Log, replace it with the new changes, and refresh the architecture snapshot if modules were added or restructured.

> **Note for Claude (or anyone helping with this project):** read this file first before answering questions about OllieEngine. It has the architecture, the most recent commit's changes, and where things stand — use it as the starting context instead of re-deriving it from scratch each session.

Each commit gets two kinds of questions: **learning questions**, aimed at building up Ollie's understanding of C++ / engine programming / 3D graphics through the code just written (since 12 Oct 2026 these live per lesson, with a recap and a marked quiz, in the local git-ignored `lessons/` folder; if Ollie says to skip an unfinished lesson, its quiz is dropped rather than carried over); and **harder review questions** (kept below), which behave more like a code review and come with a possible solution attached, for the cases worth just knowing the answer to. The suggested commit message for each session is given in chat only, not kept in this file.

> **Question-writing preferences (Ollie's feedback, 10 Sept 2026) — apply to every future set:**
> - No OpenGL/graphics-API history or "deprecated feature" trivia (e.g. core vs. compatibility profile). Skip that entirely, not useful.
> - Mix in more questions about C++ itself — syntax/semantics, memory management (ownership, lifetimes, RAII, smart vs. raw pointers) — and abstract engine-architecture design, not just OpenGL/graphics mechanics.
> - Don't ask Ollie to reason about engine features that don't exist yet (e.g. "what would you need to add for X" when X isn't implemented). Note it as a roadmap/TODO item instead of turning it into a question.
> - Close each learning-question set with a small hands-on programming task rather than another conceptual question.
> - If a question set goes unanswered before the next session, merge its still-open items into the new set rather than dropping them. (Bugs flagged in "harder questions" stay listed regardless, until they're actually fixed in code — separate from whether the quiz questions themselves got answered.)
> - Keep this file to one copy — the repo's own `PROJECT_STATUS.md`. Don't mirror it anywhere else.

## What OllieEngine is

A small custom C++ game engine, built from scratch on top of GLFW (windowing/input), GLEW (OpenGL 3.3 core function loading), and GLM (vector/matrix math), using CMake. It's a learning/hobby engine project — currently a single "engine" static-ish library (`engine/`) consumed by a sample game executable (`source/`). Assets (shaders, materials, textures, models) live in `assets/` and are loaded at runtime through the engine's `FileSystem`.

## Architecture snapshot

**`engine/source/`** — the engine library, namespace `eng`
- `Engine` (singleton) — owns the GLFW window/context, the main loop with delta time, the `InputManager`, the `GraphicsAPI` as a `std::unique_ptr<GraphicsAPI>` (an `OpenGLGraphicsAPI` is created in `Init()` once the GL context is current; `GetGraphicsAPI()` returns the interface), the `FileSystem`, the `TextureManager`, the physics backend as a `std::unique_ptr<PhysicsAPI>` (a `BulletPhysicsAPI`, created after the graphics API; `Step(deltaTime)` at the top of each frame, before `Application::Update`), **the `AudioManager` (`Init()` after physics, before `Application::Init()`; result ignored) `(new)`**, and the active `Scene` (as a `shared_ptr`; `SetScene(std::shared_ptr<Scene>)` shares ownership with the game, which fixed the double delete in review item 37). `m_audioManager` and `m_physicsAPI` are declared before `m_currentScene`, so the scene (with its sounds and rigid bodies) is destroyed first. `Init()` first calls `Scene::RegisterTypes()` then `Application::RegisterTypes()`, before GLFW starts. Registers GLFW callbacks (plus a GLFW error callback). Each frame it pulls `CameraData` from the scene's main camera (including the camera's world position) and a `std::vector<LightData>` from `Scene::CollectLights()`, passes both to `RenderQueue::Draw`, swaps buffers, then clears the input manager's "mouse moved" flag. Captures the cursor at startup (`GLFW_CURSOR_DISABLED`); the old/new mouse shift now happens only in the cursor callback.
- `Common.h` — plain data structs shared between scene and renderer: `CameraData` (view + projection + `position`) and `LightData` (colour + world position).
- `Application` — interface (`Init` / `Update` / `Destroy`) that game code implements; the engine drives it each frame. Now has a virtual destructor and a virtual `RegisterTypes()` (empty by default) where the game registers its own `GameObject` subclasses.
- `input/InputManager` — keyboard state, mouse button state and old/new cursor position via GLFW callbacks. `Set/IsMousePositionChanged()`: set by the cursor callback, cleared at end of frame.
- `io/FileSystem` — resolves the executable and `assets/` folders (CMake-injected `ASSETS_ROOT` override); `LoadAssetFile()` / `LoadAssetFileText()` take paths relative to `assets/`.
- `graphics/GraphicsAPI` — abstract renderer interface (pure virtuals) and the only way the engine talks to the GPU. Hands out plain `uint32_t` handles (`BufferHandle`, `VertexArrayHandle`, `TextureHandle`, `ShaderHandle`). Covers shaders (create/destroy, uniform locations, `SetUniform` overloads, `SetTexture`), buffers + vertex arrays, textures, clear, and bind/draw. Non-virtual helpers stay in the base: `BindMaterial()` and `GetDefaultShaderProgram()`, which lazily builds and caches a built-in shader (MVP + world-space position/normal; diffuse + Phong specular using `uLight` and `uCameraPos`) used by every glTF-loaded material. No `GL/glew.h` in any engine header.
- `graphics/opengl/OpenGLGraphicsAPI` — the OpenGL backend and the only file that calls `gl*`: `glewInit` + depth test in `Init()`, shader compile/link checks, VBO/EBO/VAO creation (converts `VertexElementType` to `GL_FLOAT`), mipmapped `GL_TEXTURE_2D` creation (`GL_RGB`/`GL_RGBA` by channel count), uniforms, clear, `glDrawElements`/`glDrawArrays`. Its destructor releases the default shader first, because `~ShaderProgram` calls back into the API.
- `graphics/ShaderProgram` — holds a `ShaderHandle` and cached uniform locations; `Bind()`, `SetUniform` overloads for float, float pair, `glm::mat4` and `glm::vec3`, and `SetTexture()` all forward to `GraphicsAPI`.
- `graphics/Texture` — `Texture::Load(path)` via stb_image; the GPU texture is created and freed through `GraphicsAPI` (`TextureHandle`). `TextureManager` caches `shared_ptr<Texture>` by path (`GetOrLoadTexture`).
- `graphics/VertexLayout` — `VertexElement` + `VertexLayout`; `VertexElement::type` is the engine's own `VertexElementType` enum (`Float`), not a GL enum. Attribute-slot constants `PositionIndex = 0`, `ColorIndex = 1`, `UVIndex = 2`, `NormalIndex = 3`, matching `layout (location = N)` in the shaders.
- `render/Material` — shader + float/float2/texture params; `Material::Load()` from JSON `.mat`.
- `render/Mesh` — owns a vertex buffer, index buffer and vertex array (handles from `GraphicsAPI`) built from a `VertexLayout`; non-copyable. Drawn through `GraphicsAPI::BindMesh`/`DrawMesh`; exposes `GetVertexArray()`, `GetVertexCount()`, `GetIndexCount()` (replacing `Bind()`/`Draw()`). `Mesh::CreateBox(extents = vec3(1))` (was `CreateCube()`) builds a 24-vertex textured box of any size (position, colour, UV, normal; stride 11 floats); UVs stay 0–1 per face, so big boxes stretch the texture. `Mesh::Load` is disabled (`#if 0`), superseded by `GameObject::LoadGLTF`.
- `physics/` — the engine side of physics, behind an abstract backend (refactored 6 Dec). ollie may add Box3D as a second backend later, so Bullet-specific quirks are left alone.
  - `PhysicsAPI` — abstract interface (pure virtuals): `Init`, `Step`, body create/destroy/transform, character create/destroy/walk/jump/on-ground/position. Works with `uint32_t` handles (`BodyHandle`, `CharacterHandle`, 0 = invalid) and plain descriptions (`ColliderDesc`, `BodyDesc`); also defines `BodyType` and `ColliderType`.
  - `bullet/BulletPhysicsAPI` — the Bullet backend and the only place that uses `bt*` types. Owns the world pieces and a single `btGhostPairCallback`, plus a map from handle to shape/motion state/body (or shape/ghost/controller), all `unique_ptr`s. Gravity −9.81 on Y; `Step` calls `stepSimulation(dt, 4, 1/60)`. Every body is added with group `StaticFilter`, mask `AllFilter`.
  - `Collider` — just a `ColliderDesc` (type and size). `BoxCollider(extents)` stores half extents, `SphereCollider(radius)`, `CapsuleCollider(radius, height)`. The backend builds the real shape.
  - `RigidBody` — keeps type, `shared_ptr<Collider>`, mass, friction and transform until `AddToWorld()`, when the `PhysicsAPI` creates the body and returns a handle. `Set/GetPosition` and `Set/GetRotation` work before and after that. The destructor removes the body from the world.
  - `KinematicCharacterController(radius, height, position)` — holds a `CharacterHandle`. Starts at the owner's world position. `Walk(dir)` (per-physics-tick displacement), `Jump(v)` only when on the ground, `OnGround()`, `GetPosition()` = capsule centre + `(0, height + 0.05 + radius, 0)` as eye height, `GetRotation()`. The Bullet side is a ghost capsule with step height and slope limits.
- **`audio/` — sound through miniaudio (`(new)`). The headers only forward-declare `ma_*` types; `MINIAUDIO_IMPLEMENTATION` is defined in `AudioManager.cpp`.**
  - **`AudioManager` — owns the single `ma_engine` (device + mixer); `Init()`, `GetEngine()`, `SetListenerPosition(pos)` (listener 0, position only, no direction).**
  - **`Audio` — one sound: file bytes (`m_buffer`) → `ma_decoder` → `ma_sound`, spatialised. `static Load(path)` (relative to `assets/`, `nullptr` on failure, no log), `Play(loop)`, `Stop()` (also rewinds), `IsPlaying()`, `SetPosition`, `Set/GetVolume` (clamped 0–1). The destructor uninitialises the sound, then the decoder.**
- `render/RenderQueue` — collects `RenderCommand`s; `Draw(graphicsAPI, cameraData, lights)` sets `uModel`/`uView`/`uProjection`, `uCameraPos`, and, if there is at least one light, `uLight.color`/`uLight.position` from `lights[0]`, on each command's shader.
- `scene/GameObject` — name, parent, owned children, lifecycle, position / quat rotation / scale, components. `GetWorldTransform()` composes through the parent chain; `GetWorldPosition()` returns the world-space origin. Knows its `Scene` (`m_scene`, `GetScene()`), and `SetParent()` forwards to `Scene::SetParent`. `SetActive()` / `IsActive()`: an inactive object skips `Update()` for its components and whole subtree, so it also stops rendering. `FindChildByName(name)`: depth-first search including itself. Virtual `Init()` and `LoadProperties(json)` (both empty by default); `GetWorldRotation()` (parent chain product) and `SetWorldPosition`/`SetWorldRotation`, which convert a world value into the local one through the inverse of the parent's world transform/rotation. `static LoadGLTF(path, Scene*)` parses a glTF with cgltf and rebuilds `scenes[0]` as a `GameObject` tree under a `"Result"` root in the given scene (was the engine's current scene): one object per node (transform from `matrix` via `glm::decompose`, or TRS), a `Mesh` + `MeshComponent` per triangle primitive (`POSITION`, `COLOR_0`, `TEXCOORD_0`, `NORMAL`), and a default-shader `Material` with the base-colour texture from `TextureManager`. It also reads every glTF animation into an `AnimationClip` (translation/rotation/scale channels merged into one `TransformTrack` per node, targeted by node name) and, if there are any, adds an `AnimationComponent` to `"Result"` with each clip registered by name. The cgltf implementation lives in `GameObject.cpp`. Data members are `protected`. `GameObjectFactory` (Meyers singleton) maps a type name to an `ObjectCreator<T>` (`new T()`); the `GAMEOBJECT(Class)` macro adds `static Register()`, which registers the class under its own stringised name.
- `scene/Component` — base class with RTTI-free type ids (`COMPONENT(Class)`), back-pointer to its owner. Virtual `Init()` (empty by default), called by `GameObject::AddComponent` right after `m_owner` is set; `AddComponent` ignores `nullptr`. Virtual `LoadProperties(json)` (empty by default). `ComponentFactory` (Meyers singleton) maps a name to a `ComponentCreator<T>`; `COMPONENT(Class)` now also adds `static Register()` and fully qualifies `eng::Component` so game-side components can use it.
- `scene/components/PhysicsComponent` — holds a `shared_ptr<RigidBody>`. `Init()` copies the owner's world position and **world rotation (was local)** into the body and adds it to the world (so set the object's transform *before* adding the component). `Update()` copies the body's transform back with **`SetWorldPosition`/`SetWorldRotation` (was the local setters)** for `Dynamic` bodies only. `LoadProperties`: `collider` `{type: box|sphere|capsule, x/y/z | r | r,h}` and `body` `{mass, friction, type: static|dynamic|kinematic}` → `SetRigidBody`.
- `scene/components/MeshComponent` — `shared_ptr<Mesh>` + `shared_ptr<Material>`; submits a `RenderCommand` each `Update()`; skips silently if either is null. Default constructor, `SetMesh`/`SetMaterial`, and `LoadProperties`: `material` (a `.mat` path) and `mesh` `{type: "box", x, y, z}` (only boxes so far).
- `scene/components/CameraComponent` — view matrix from position+rotation (own scale excluded) × parent world transform, inverted; perspective projection.
- `scene/components/PlayerControllerComponent` — owns a `unique_ptr<KinematicCharacterController>(0.4, 1.2, owner world position)` created in `Init()`. Mouse look (only when the mouse moved, no button needed) accumulates yaw `m_yRot` and pitch `m_xRot` in degrees (× sensitivity 4.5 × `deltaTime`), pitch clamped to ±89°, rotation = `yaw(worldY) * pitch(localX)`. WASD builds a normalised move vector → `Walk(move * 10 * deltaTime)`; Space → `Jump((0, 5, 0))`. Writes the controller's position back to the owner every frame. **`OnGround()` `(new)`.**
- `scene/components/RotatingComponent` — spins its owner around an axis. Default constructor and `SetSpeed`/`SetAxis`, but not registered and no `LoadProperties` yet, so scene files can't use it.
- `scene/components/LightComponent` — data-only component holding a light colour (default white). Its position comes from its owner. `LoadProperties`: `color` `{r, g, b}`.
- `scene/components/AnimationComponent` — keyframe playback. Data structs `KeyFrameVec3`/`KeyFrameQuat` → `TransformTrack` (per target name: position/rotation/scale keys) → `AnimationClip` (name, duration, tracks). Holds clips as `shared_ptr` by name (`RegisterClip`); `Play(name, loop)` switches clip and resolves track names to child `GameObject*`s once (`BuildBindings`); `Update` advances time (wrap with `fmod` or stop) and sets local TRS using linear `glm::mix` for vectors and `glm::slerp` for rotations. `IsPlaying()`.
- **`scene/components/AudioComponent` — clips by name (`unordered_map<string, shared_ptr<Audio>>`). `LoadProperties`: `audio` array of `{name, path, volume}` (volume defaults to 1). `Play(name, loop)`, `Stop(name)`, `IsPlaying(name)`; `Update()` copies the owner's world position into the clips that are playing `(new)`.**
- **`scene/components/AudioListenerComponent` — sends its owner's world position to `AudioManager::SetListenerPosition` every frame `(new)`.**
- `scene/Scene` — owns root `GameObject`s; `CreateObject` (sets each object's `m_scene`), `SetParent()` with cycle check, main camera, `CollectLights()`. `static RegisterTypes()` registers the engine's components (Animation, Camera, Light, Mesh, Physics, PlayerController, Audio, AudioListener). `CreateObject(type, name, parent)` builds through `GameObjectFactory`. `static std::shared_ptr<Scene> Load(path)` parses a JSON scene file: every entry of `objects` goes through the recursive `LoadObject(json, parent)`, which creates the object (`type: "gltf"` + `path` → `LoadGLTF`; another `type` → the factory; no `type` → plain `GameObject`), reads `position`, `rotation` (raw quaternion x/y/z/w) and `scale`, calls the object's `LoadProperties`, creates each `components` entry by `type` through `ComponentFactory` (`LoadProperties`, then `AddComponent`, which runs the component's `Init`), recurses into `children`, and finally calls the object's `Init()` (so children are initialised before their parent). `camera` names the main camera object.

**`source/`** — the sample game executable
- `main.cpp` — creates the `Game`, initializes the `Engine` at 1920×1080, runs the loop.
- `Game` — `RegisterTypes()` registers `Player` and `TestObject`. `Init()` is now just `Scene::Load("scenes/scene.sc")`, kept in a `std::shared_ptr<Scene> m_scene` and shared with the engine through `SetScene(scene)` (fixed double ownership, review item 37); no null check. The old hand-built scene is kept under `#if 0`.
- `Player` — `GAMEOBJECT(Player)`, created from the scene file with its camera, controller, **audio listener, audio clips `(new)`** and the gun as a `gltf` child. `Init()` (called by the loader) hides `bullet_33`/`BOOM_35` and stores **the gun's `AnimationComponent` (was its own empty one, review item 38) and its own `AudioComponent` and `PlayerControllerComponent` `(new)`**. `Update()` calls `GameObject::Update` first, then plays the `"shoot"` animation **and sound on left click when the animation isn't already playing, `"jump"` on Space, and a looping `"step"` while WASD is held on the ground `(new)`**.
- `TestObject` — `Mesh::CreateBox(vec3(1))` + `brick.mat`. `GAMEOBJECT(TestObject)`; not used by the current scene file.

**`assets/`** — **`audio/` (`shoot.wav` 0.17 s, `step.wav` 1.05 s, `jump.wav` 0.29 s) `(new)`**, `scenes/scene.sc` (JSON: a 2×1×5 brick box, the `MainPlayer` at `(0, 2, 7)` with the gun child, a static 20×2×20 brick ground at the origin, a dynamic 1 m box dropped from `(0, 7, 0)`, a white light at `(0, 5, 0)`; Suzanne is no longer loaded), `shaders/vertex.glsl` / `fragment.glsl` (diffuse only; used by `brick.mat`), `materials/brick.mat` + `suzanne.mat` (`suzanne.mat` now unused), `textures/brick.png`, `Models/suzanne/`, `Models/sten_gunmachine_carbine/` (Sketchfab glTF, 71 nodes / 31 meshes / 3 materials, animations `shoot` (0.25s) and `reload` (4.46s), all `LINEAR`; `license.txt` included). Copied next to the binary post-build.

**Third-party** (`engine/thirdparty/`): GLFW 3.4, GLEW, GLM 1.0.1 (now also `gtx/matrix_decompose`, which needs `GLM_ENABLE_EXPERIMENTAL`), stb_image, nlohmann/json, cgltf, **miniaudio (single header) `(new)`**, Bullet 3.25 (`bullet3-3.25/`, the full 343 MB / 7,600-file release; only `src/` plus the top-level CMake files are actually used).

**Build**: root `CMakeLists.txt` builds the `OllieEngine` executable and links the `Engine` library; `engine/CMakeLists.txt` lists every engine source, uses `include_directories()` and VS `source_group` folders. Bullet is pulled in with `add_subdirectory(thirdparty/bullet3-3.25)` after turning off its unit tests, demos, extras and shared libs, with `CMAKE_POLICY_VERSION_MINIMUM 3.5` (Bullet's `cmake_minimum_required` is too old for CMake 4); the engine links `LinearMath`, `BulletCollision`, `BulletDynamics`. **`miniaudio` is an INTERFACE library that carries its include path and the per-platform system audio libraries `(new)`.** Ollie's local `build/` was configured for Visual Studio 18 2026 with `USE_MSVC_RUNTIME_LIBRARY_DLL=ON` in the cache; that option isn't set in CMake, so a fresh configure builds Bullet with the static runtime (see review item 9). The root `CMakeLists.txt` adds `engine/thirdparty/json` to the include path. `gen_proj_vs2022.bat` was deleted in 961da5f; its replacement `gen_proj.bat` generates for `"Visual Studio 18 2026"` with `-DCMAKE_POLICY_VERSION_MINIMUM=3.5`, and the stale `.gitignore` line is gone. `engine/thirdparty/glew/glew.pc` gets rewritten with the build machine's drive letter (C: on the laptop, E: on the desktop). That's build noise, so leave it out of commits.

## Latest work (23 Dec 2026)

Audio with miniaudio (course lesson):

- New `audio/AudioManager` (one `ma_engine`, owned by `Engine`) and `audio/Audio` (one sound decoded from memory, spatialised).
- New `AudioComponent` (named clips from the scene JSON) and `AudioListenerComponent`, both registered in `Scene::RegisterTypes()`.
- `Player` plays shoot, jump and step sounds; `PlayerControllerComponent::OnGround()` added so steps only play on the ground.
- Fixed review item 38: `Player` uses the gun's `AnimationComponent`, so shooting animates again.
- The window is now 1920×1080.

Also recorded here because the 6 Dec commit didn't update this file: physics moved behind the abstract `PhysicsAPI`, with all Bullet code in `physics/bullet/BulletPhysicsAPI`. `PhysicsManager` is gone. That closed review items 1, 5 and 13 and narrowed 14.

## Learning questions

These now live with each lesson in `lessons/` (local only, git-ignored; each machine has its own copy, and the desktop's copy was started 17 Oct). The current lesson is `lessons/audio-miniaudio.md` (written on the laptop, 23 Dec); its quiz also carries the two `bullet-physics` questions that still apply after the `PhysicsAPI` refactor. The previous one, `lessons/scene-loading.md` (28 Nov), is on the desktop only and also carries the unanswered `character-controller` questions; its quiz status isn't visible from the laptop. On 25 Oct Ollie said to skip the unanswered `specular-and-gltf-scenes` and `gltf-animation` quizzes, so they are not merged.

Hands-on tasks still open across lessons:
- Play the jump sound only when the player really jumps *(new, 23 Dec)*.
- Register `RotatingComponent` with a `LoadProperties` (axis + speed), and let scene files give `rotation` as Euler degrees *(new, 28 Nov)*.
- Flatten movement onto the ground plane, drop `deltaTime` from mouse look, and make `Walk()` frame-rate independent *(new, 29 Oct)*.
- Spawn a new dynamic box above the ground each time a key is pressed *(open since 25 Oct)*.
- Show `BOOM_35` only while `"shoot"` plays *(open since 18 Oct; the click-to-shoot part was done 29 Oct)*.
- In `ParseGLTFNode`, add the `MeshComponent` outside the `if (primitive.material)` block and guard a null `node->name` *(open since 17 Oct)*.
- Parent the light under a rotating object so it orbits *(open since 12 Oct)*.
- `GameObject::LookAt(target, up)` via `glm::quatLookAt` *(open since 24 Sept)*.

## A few harder questions (with possible solutions)

More "code review" than "learning exercise" — real gaps or bugs, each with one reasonable way to close it. Items 46–49 are new on 23 Dec (audio); items 37–45 date from 28 Nov (scene loading); items 2–8 date from 29 Oct; the rest were open before.

*Closed 23 Dec:* item 38 (the gun's animation component). *Closed or narrowed 6 Dec (`PhysicsAPI` refactor):* items 1, 5 and 13 closed, item 14 narrowed.

*Closed or narrowed 28 Nov:* item 23 closed (`LoadGLTF` takes a `Scene*`); item 10 narrowed (dynamic bodies now sync in world space and `Init()` uses world rotation); item 6 narrowed (spawn comes from the owner); item 8 narrowed (`Init()` is virtual and called by the scene loader); item 22 narrowed (`Game.cpp` no longer dereferences the gun). Items 2–4 (frame-rate-dependent walk and turn, pitched move direction) are untouched and still open.

*Closed 29 Oct:* the Bullet repo bloat (961da5f untracked and ignored the unused folders); the mouse "old" position shifted in two places (now only in the callback, but see item 7).

*Closed 25 Oct:* the commented `Mesh::Load` declaration in `Mesh.h` is gone (the `#if 0` body and the rest of item 23 remain).

*Closed 18 Oct:* none (this commit added animation without touching the open items).

*Closed 17 Oct:* cube normal had 2 components (fixed to 3); `Mesh::Load` only loaded the first primitive (`LoadGLTF` loads every primitive of every node); Suzanne path casing (`Suzanne.gltf` now matches; the `models/` vs `Models/` folder casing still differs).

1. *Closed 6 Dec: the Bullet backend owns each motion state in a `unique_ptr`.*

2. **Walk speed depends on frame rate.** `setWalkDirection` is a displacement applied on *every* 1/60 s physics tick, but `PlayerControllerComponent` passes `speed * deltaTime` per frame: 10 m/s at 60 FPS, ~4 m/s at 144 FPS, 20 m/s at 30 FPS.
   *Possible solution:* `Walk(move * m_moveSpeed / 60.0f)`, or expose `setVelocityForTimeInterval(velocity, deltaTime)` instead.

3. **Mouse look depends on frame rate again.** The yaw/pitch deltas are multiplied by `deltaTime`, but a mouse delta is already per frame (the same issue was closed on 1 Oct).
   *Possible solution:* remove `* deltaTime`; retune `m_sensitivity` to degrees per pixel (~0.1).

4. **Movement uses the pitched forward vector.** Looking down sends most of `move` into the floor, so W gets slower the further you look down.
   *Possible solution:* zero `front.y` (and `right.y`) and renormalise before building `move`.

5. *Closed 6 Dec: the backend owns the capsule shape, and one ghost-pair callback is installed in `BulletPhysicsAPI::Init`.*

6. **Spawn position and eye height disagree.** *(narrowed 28 Nov)* The ghost now starts at the owner's world position, but that position is treated as the *capsule centre*, while `GetPosition()` returns the *eye* (centre + 1.65 m). So the `MainPlayer` at y = 2 jumps to y = 3.65 on its first update, and the eye is still 0.65 m above the top of the capsule, so it can clip into low ceilings.
   *Possible solution:* subtract the same eye offset when spawning (`position - offset`), and put the eye inside the capsule (e.g. centre + `height/2 + radius - 0.1`).

7. **Mouse delta is lossy and jumps on the first event.** `m_mousePositionOld` starts at `(0, 0)`, so the first cursor event (around the window centre) snaps the view; and with several cursor events in one frame only the last delta survives, because each callback overwrites "old".
   *Possible solution:* accumulate `m_mouseDelta` in the callback (ignoring the first event), consume and clear it once per frame.

8. **`GameObject` internals are `protected` now.** Subclasses can set `m_parent`/`m_children`/`m_scene` directly and bypass `SetParent`'s cycle check and scene bookkeeping; `Player` doesn't need any of them. `Init()` is now virtual and called by `Scene::LoadObject`, but `Scene::CreateObject<T>` still doesn't call it, so code-created objects must still call it by hand.
   *Possible solution:* back to `private` with protected accessors if needed; give `GameObject` a virtual `Init()` that `Scene::CreateObject` calls.

9. **A fresh configure will probably fail to link (MSVC runtime mismatch).** Bullet's `USE_MSVC_RUNTIME_LIBRARY_DLL` defaults to `OFF`, and then Bullet rewrites `/MD` to `/MT` for its own libraries while the engine stays `/MD` → `LNK2038 RuntimeLibrary mismatch`. The laptop's `build/CMakeCache.txt` has it `ON`, set by hand, so it works there but not on a clean clone or the desktop. Separately, `option(BUILD_UNIT_TESTS OFF)` passes `OFF` as the *help text*; it only ends up off because `option()` defaults to `OFF`.
   *Possible solution:* before `add_subdirectory`, `set(USE_MSVC_RUNTIME_LIBRARY_DLL ON CACHE BOOL "" FORCE)` and the same `set(<name> OFF CACHE BOOL "" FORCE)` form for the other switches; also `BUILD_BULLET3 OFF` to skip the unused Bullet3/OpenCL/SoftBody libraries.


10. **Static and kinematic bodies never follow their object.** *(narrowed 28 Nov: dynamic bodies now write back with `SetWorldPosition`/`SetWorldRotation`, and `Init()` uses world rotation.)* Static and kinematic bodies are placed once in `Init()` and never follow their `GameObject` again (a kinematic body is supposed to be driven by game code every frame).
   *Possible solution:* for `Kinematic` bodies, push the owner's world position/rotation into the body every `Update()` (through the motion state); for `Static`, re-push only when the object was moved.

11. **Collider size is independent of the object's scale.** The ground's `groundExtents` has to be passed to both `CreateBox` and `BoxCollider`, and `SetScale` on a physics object changes the mesh but not the collider.
   *Possible solution:* apply the owner's scale with `shape->setLocalScaling(...)` in `PhysicsComponent::Init` (and keep extents at 1), or build both mesh and collider from one size.


12. **No interpolation, and long frames lose time.** `stepSimulation(dt, 4, 1/60)` runs fixed 60 Hz steps and leaves the remainder for the motion state to interpolate, but `RigidBody::GetPosition/GetRotation` read `getWorldTransform()` (the last whole step), so on a high-refresh monitor the box moves in visible steps. A frame longer than 4/60 s (e.g. the first frame after loading the gun) drops the extra time, so physics briefly runs in slow motion.
   *Possible solution:* read through `m_body->getMotionState()->getWorldTransform(tr)` for dynamic bodies; clamp or log very large `deltaTime`.


13. *Closed 6 Dec: `Collider` is now a plain description with no raw pointer.*


14. **Every body is in the static collision group.** *(narrowed 6 Dec: the `RigidBody` getters are safe without a body, and mass and friction are now used.)* `BulletPhysicsAPI::CreateBody` adds all bodies with group `StaticFilter`, even dynamic ones. It works because the mask is `AllFilter`, but future filtering by group would misbehave.
   *Possible solution:* choose the group from `BodyType`. Low priority while Bullet may be replaced.


15. **One-shot clips stop one frame short.** In `AnimationComponent::Update`, when `m_time > duration` and not looping, it resets and returns before sampling, so the object freezes on the previous frame's pose rather than the clip's final keys. A `duration` of 0 would also `fmod` by zero.
   *Possible solution:* clamp `m_time` to `duration`, apply that pose, then stop; skip the wrap when `duration <= 0`.


16. **Interpolation mode is ignored.** Every sampler is treated as `LINEAR`. `STEP` gets smoothed, and `CUBICSPLINE` outputs hold 3 values per key (in-tangent, value, out-tangent), so `values[i]` would be wrong. The Sten's clips are all `LINEAR`, so it's latent.
   *Possible solution:* store `sampler->interpolation` on the track; for `STEP` return `keys[i0].value`, for `CUBICSPLINE` read every third value (or evaluate the Hermite spline).


17. **Raw pointers that can dangle.** `m_clip` points into a clip owned by `m_clips`; `RegisterClip` with the playing clip's name frees it. `m_bindings` holds `GameObject*`s that die if a child is destroyed.
   *Possible solution:* hold `std::shared_ptr<AnimationClip>` for the current clip; rebuild bindings (or check `IsAlive()`) when the hierarchy changes.


18. **Quaternion `Interpolate` returns `glm::vec3(0.0f)` for empty keys.** It compiles via `glm::quat`'s implicit Euler-angle constructor and happens to give identity.
   *Possible solution:* `return glm::quat(1.0f, 0.0f, 0.0f, 0.0f);`.


19. **`AnimationComponent` loose ends.** `AnimationClip::looping` is never read; `ObjectBinding::object` duplicates the map key and the `unique_ptr<ObjectBinding>` adds an allocation per object for no gain; the `orentation` typo is back in `ParseGLTFNode`; key lookup is a linear scan per frame (fine at 6 keys, slower for the 71-key `reload`).
   *Possible solution:* drop `looping` or use it as `Play`'s default; `unordered_map<GameObject*, std::vector<size_t>>`; fix the spelling; remember the last key index and search forward from it.


20. **Primitives without a material are dropped**. In `ParseGLTFNode`, `object->AddComponent(new MeshComponent(mesh, mat))` is inside `if (primitive.material)`, so a primitive with no material builds a mesh and discards it.
   *Possible solution:* add the component after the material block; the default-shader material works untextured.


21. **Null `node->name` crashes**. glTF names are optional; `CreateObject(node->name, …)` constructs a `std::string` from `nullptr`. The animation loader's `track.targetName = node->name` has the same problem.
   *Possible solution:* `node->name ? node->name : "Node"`.


22. **`LoadGLTF` fails silently and `Game.cpp` doesn't check**. Every early return gives `nullptr` with no log *(28 Nov: `Game.cpp` no longer dereferences the result; `Scene::LoadObject` checks it, but a missing gun now just vanishes silently)*. `data->scenes[0]` is read without checking `scenes_count` (and ignores `data->scene`, the file's default scene).
   *Possible solution:* log the path and reason at each early return; use `data->scene ? data->scene : &data->scenes[0]` after checking `scenes_count`; null-check results in `Game::Init`.


23. *Closed 28 Nov: `LoadGLTF` takes the target `Scene*`.*


24. **Alpha-mask materials ignored**. Two of the Sten's materials are `alphaMode: MASK`, but the shader never discards, so cut-out texels draw solid.
    *Possible solution:* read `alphaMode`/`alphaCutoff` into the material and `if (texColor.a < uAlphaCutoff) discard;`.


25. **Two lighting shaders have diverged**. The built-in default shader has specular; `assets/shaders/fragment.glsl` (bricks) doesn't, so the same light looks different on different objects. Keeping GLSL in C++ strings also means no hot-editing.
    *Possible solution:* make the default shader load the asset shader files (or bring `fragment.glsl` up to date and share it).


26. **Specular on faces turned away from the light**. `spec` isn't gated on `diff > 0`, so back-facing surfaces can catch highlights at grazing angles.
    *Possible solution:* `if (diff > 0.0)` around the specular term (or multiply by `step(0.0, dot(norm, lightDir))`).


27. **`ParseGLTFNode` has external linkage**. It's a free function at namespace scope in `GameObject.cpp` with no header declaration; another `.cpp` defining the same signature would be an ODR violation / link error. The new `ReadScalar`/`ReadVec3`/… lambdas are namespace-scope variables in the same file with the same issue.
    *Possible solution:* mark it `static` or put it in an anonymous namespace.


28. **Negative scale flips winding** *(latent)*. The gun's `(-1, 1, 1)` scale reverses triangle winding; fine now, but if `GL_CULL_FACE` is enabled it will render inside-out.
    *Possible solution:* when the model matrix determinant is negative, flip `glFrontFace` for that draw, or mirror the asset instead.


29. **Dead code**. `Mesh::Load` under `#if 0`, the commented cgltf include in `Mesh.cpp`, and the unused `suzanne.mat`.
    *Possible solution:* delete; git history keeps it.


30. **The normal matrix is recomputed per vertex on the GPU** *(open since 12 Oct; now in both shaders)*.
    *Possible solution:* compute `glm::transpose(glm::inverse(glm::mat3(model)))` once per draw on the CPU and upload `uNormalMatrix`.


31. **No light means a black scene** *(open since 12 Oct)*. Empty `lights` leaves `uLight` zero; no ambient term yet.
    *Possible solution:* upload a default light when none exist.


32. **`Mesh` never frees its GL objects** *(open since 10 Oct, and now matters more: the gun creates 31 meshes)*.
    *Possible solution:* `~Mesh()` calling `glDeleteVertexArrays`/`glDeleteBuffers`, like `~Texture()`.


33. **`Texture` still mishandles 1- and 2-channel images** *(narrowed 17 Oct)*. RGB/RGBA are handled now, but grey or grey+alpha images (e.g. the unused `material_0_baseColor2.png`) still upload as `GL_RGB`, and odd row widths need `GL_UNPACK_ALIGNMENT` 1.
    *Possible solution:* map 1 → `GL_RED`, 2 → `GL_RG` (with swizzle), or ask stb_image for 4 channels always; set unpack alignment to 1.


34. **`TextureManager` never releases anything**. It holds a `shared_ptr` forever, so textures live until the engine dies; a failed load also caches `nullptr` for that path.
    *Possible solution:* fine for now; later, store `weak_ptr` or add an explicit unload/garbage-collect pass.


35. **The camera's hand-built world matrix only strips its own scale, not its parent's** *(open since 24 Sept)*.
    *Possible solution:* build position+rotation only up the whole chain, or accept ancestor scale and use `GetWorldTransform()`.


36. **Direct uniform-pushing around `Material`** *(open seven commits running)* — `uCameraPos` joined the light uniforms in `RenderQueue::Draw`.
    *Possible solution:* route per-draw uniforms through `Material`/`Bind()`.


37. **(Fixed 5 Dec 2026) The scene is deleted twice on exit.** `Scene::Load` returns a `shared_ptr<Scene>`, `Game` keeps it in `m_scene`, and passes `scene.get()` to `Engine::SetScene`, which does `m_currentScene.reset(scene)` into a `unique_ptr`. Two owners: when `Engine::Destroy` resets the application, `Game`'s `shared_ptr` deletes the scene, and later the engine's `unique_ptr` deletes the same pointer again (undefined behaviour; usually a crash or heap corruption at shutdown).
    *Possible solution:* pick one owner. Simplest: `Engine` stores `std::shared_ptr<Scene>` and `SetScene(std::shared_ptr<Scene>)`; `Game` can keep its copy or drop `m_scene`.

38. *Closed 23 Dec: `Player::Init` uses `gun->GetComponent<eng::AnimationComponent>()`. The unused empty `AnimationComponent` is still on `MainPlayer` in `scene.sc`.*

39. **A bad scene file crashes, and `Game::Init` can't tell.** `nlohmann::json::parse` throws `parse_error` on malformed JSON (a missing comma), and nothing catches it, so the program terminates; the `json.empty()` check never sees that case. A missing file returns `nullptr`, and `Game::Init` hands it to the engine and still returns `true`.
    *Possible solution:* `auto json = nlohmann::json::parse(contents, nullptr, false); if (json.is_discarded()) { log; return nullptr; }`; in `Game::Init`, `if (!scene) return false;`.

40. **`PhysicsComponent::LoadProperties` accepts half a description.** A `body` with no `collider` builds a `RigidBody` with a null collider, whose getters then crash (item 14). A `collider` with no `body` is silently ignored. An unknown collider `type` returns, but an unknown body `type` silently becomes static.
    *Possible solution:* require both blocks, log what's missing, and treat an unknown body type as an error.

41. **Scene rotations are raw, un-normalised quaternions.** `ObjectCollide` has `(x 1, y 2, z 0, w 1)`, length √6. `SetRotation` doesn't normalise and `glm::mat4_cast` assumes a unit quaternion, so on its first frame the box is drawn scaled and sheared until physics writes back Bullet's normalised rotation. Raw quaternions are also very hard to write by hand.
    *Possible solution:* `glm::normalize(rot)` on load; better, accept Euler degrees (`glm::quat(glm::radians(euler))`) in the file and keep quaternions internal.

42. **Unknown type names vanish silently.** A typo like `"MeshComponnet"` just produces no component; an unknown object `type` returns `nullptr` and drops the object and its whole subtree. `RotatingComponent` isn't registered and has no `LoadProperties`, so the file can't use it. Registration also relies on the class name string (`#ComponentClass`), so renaming a class silently breaks existing scene files.
    *Possible solution:* log `"Unknown component type 'X' in object 'Y'"` (and the same for objects); register `RotatingComponent` with `axis`/`speed`.

43. **Factories hand out raw owning pointers.** `CreateComponent`/`CreateGameObject` return `new T()` as a bare pointer; ownership only becomes clear when `AddComponent`/`SetParent` wraps it in a `unique_ptr`. If `LoadObject` ever returned early between creating and adding, it would leak. The two factory classes are also near copies of each other.
    *Possible solution:* return `std::unique_ptr<T>` from the creators (or have `AddComponent` take one); a single `Factory<Base>` template could serve both.

44. **Init order depends on JSON order.** A component's `Init()` runs inside `AddComponent`, before later sibling components exist and before the object's children are loaded; the object's own `Init()` runs after its children. A component whose `Init` needs a sibling (or a child) works or fails depending on where it sits in the file.
    *Possible solution:* add all components first, then call each component's `Init()` in one pass (just before or after the object's `Init()`).

45. **Loose ends in this commit.** `GetWorldRotation()` isn't `const` although `GetWorldPosition()` is; `sceneName` is read and never used (`Scene` has no name); `SetWorldRotation` ignores parent scale, so under the gun's mirrored `(-1, 1, 1)` parent the "world rotation" isn't a pure rotation (latent); the old scene code under `#if 0` in `Game.cpp`; `ComponentFactory::CreateComponent` is defined in the header while `GameObjectFactory`'s is in the `.cpp`.
    *Possible solution:* make it `const`; store the name or drop the read; delete the `#if 0` block once the scene file covers it (git keeps the history).

46. **The jump sound isn't tied to jumping.** `Player::Update` plays `"jump"` whenever Space is down and the clip isn't playing, so holding Space repeats the 0.29 s sound in mid-air. Checking `OnGround()` at that point doesn't work either: `GameObject::Update` has already run the controller's `Jump`, so the player no longer counts as grounded.
    *Possible solution:* store `bool wasOnGround = m_playerControllerComponent && m_playerControllerComponent->OnGround();` before calling `GameObject::Update`, and play the sound when `wasOnGround` and Space is down.

47. **A sound's first frame uses a stale position.** `AudioComponent::Update` only moves clips that are already playing, and `Player` calls `Play` after that update. A clip therefore starts where it last played, or at the world origin the first time, until the next frame.
    *Possible solution:* in `AudioComponent::Play`, call `SetPosition(m_owner->GetWorldPosition())` before starting.

48. **The listener has no orientation.** Only its position is set, so left/right for sounds on other objects won't follow where the player looks. Not audible yet, because every clip is on the listener's own object.
    *Possible solution:* pass the owner's world forward vector to `ma_engine_listener_set_direction`.

49. **Audio failures are silent.** `Engine::Init` ignores the result of `m_audioManager.Init()`, and `Audio::Load` returns `nullptr` for a missing or bad file without a log.
    *Possible solution:* log both; keep running without sound if the device can't be opened.


## Commit log

| Date | Summary |
|---|---|
| 2026-08-21 | Initial commit — engine core: `Engine` singleton (GLFW window/context, game loop), `Application` interface, `InputManager`, `GraphicsAPI`, `ShaderProgram`, `Material`, `Mesh`, vendored GLFW 3.4 + GLEW, sample triangle-rendering `Game`. |
| 2026-09-10 | Scene/GameObject hierarchy + `TestObject` sample — added `GameObject` (parent/child ownership, `IsAlive()`/`MarkForDestroy()`, cascading `Update()`), `Scene` (object storage, templated `CreateObject<T>()`, `SetParent()` with cycle checking), and `TestObject` as the first real `GameObject` (own shader/material/mesh, WASD-driven `uOffset`, submits to `RenderQueue`). |
| 2026-09-10 | Transform hierarchy via GLM — `GameObject` gained position/rotation/scale plus `GetLocalTransform()`/`GetWorldTransfrom()`; `ShaderProgram`, `RenderQueue`, and `TestObject` rewired to build and submit a `uModel` matrix instead of the old `uOffset` uniform (also fixed the frame-rate-dependent movement flagged last time). |
| 2026-09-13 | Component system + camera + full MVP pipeline — added `Component`/`MeshComponent`/`CameraComponent`; `RenderQueue`/`Engine` now build real `uView`/`uProjection` matrices from the scene's main camera each frame; fixed the `GetWorldTransfrom()` typo and its missing-return bug; reworked `engine/CMakeLists.txt`'s GLM linking. |
| 2026-09-19 | Mouse look/movement, depth testing, real shader-compile checking — added mouse tracking to `InputManager`/`Engine`, `PlayerControllerComponent` (look + move, attached to the camera), `GraphicsAPI::Init()` enabling depth testing, and real compile/link error checking in `CreateShaderProgram`. `TestObject` is now a static cube. |
| 2026-09-24 | Quaternion rotation + two bug fixes — `GameObject` rotation switched from Euler `glm::vec3` to `glm::quat`; `PlayerControllerComponent` mouse-look and `CameraComponent::GetViewMatrix()` rewritten for quaternions; fixed the `CreateIndexBuffer` size bug (open since the first commit) and the `PlayerControllerConmponent` typo. |
| 2026-10-01 | Parent/child + component test scene — added `RotatingComponent`, exercised nested transforms in `Game::Init()`, and removed `deltaTime` from mouse-look (closing the framerate-dependence review item). |
| 2026-10-03 | JSON materials, textures, and an assets pipeline — added `io::FileSystem`, `graphics::Texture` (stb_image), `ShaderProgram::SetTexture()`, texture params and JSON `Material::Load()`; `TestObject` became a UV-mapped brick cube; vendored stb_image + nlohmann/json; CMake copies `assets/` next to the binary. |
| 2026-10-10 | glTF model loading — added `Mesh::Load()` via cgltf, attribute-slot constants on `VertexElement`, Suzanne model + material spawned in `Game::Init()`; shaders simplified to a single `baseColorTexture`; `Mesh` takes indices by `const&`. |
| 2026-10-12 | Diffuse point lighting — `LightComponent`, `LightData`/`CameraData` in `Common.h`, `Scene::CollectLights()`, light uniforms in `RenderQueue::Draw`; normals in the vertex layout, glTF loader and new `Mesh::CreateCube()`; Lambert diffuse in the shaders; `GameObject::GetWorldPosition()`. |
| 2026-10-17 | glTF scenes + specular — `GameObject::LoadGLTF()` rebuilds a glTF node tree as `GameObject`s (every primitive, node transforms, base-colour textures) and replaces `Mesh::Load`; `TextureManager` cache; RGBA textures; built-in default shader with Phong specular and `uCameraPos`; `GameObject` knows its `Scene`; Sten gun viewmodel on the camera; cube normal count fixed. |
| 2026-10-18 | glTF keyframe animation — `AnimationComponent` (clips, per-node TRS tracks, lerp/slerp, loop or one-shot), animations read in `LoadGLTF` and attached to the loaded root; `GameObject::SetActive`/`IsActive` and `FindChildByName`; the gun hides its bullet/flash and plays `shoot` on start. |
| 2026-10-25 | Bullet rigid-body physics — vendored Bullet 3.25 as a CMake subdirectory; `PhysicsManager` (world, gravity, fixed-step simulation) owned by `Engine`; `Collider` (box/sphere/capsule) and `RigidBody` (static/dynamic/kinematic); `PhysicsComponent` syncing dynamic bodies back to their object; `Component::Init()` hook called from `AddComponent`; `Mesh::CreateCube` → `CreateBox(extents)`; a falling box lands on a static ground slab. |
| 2026-10-26 | Bullet clean-up — untracked Bullet's `examples/`, `data/`, `test/`, `Extras/`, `docs/`, `build3/`, `.ci/`, `.github/` and ignored them; removed `gen_proj_vs2022.bat`; motion state moved into a local `unique_ptr` (didn't compile; reverted in the next commit). |
| 2026-10-29 | Kinematic character controller + FPS player — `KinematicCharacterController` (ghost capsule, steps, slopes, jump); `PlayerControllerComponent` walks through it with clamped yaw/pitch mouse look; captured cursor and "mouse moved" flag; game-side `Player` object with the gun viewmodel and click-to-shoot; `AnimationComponent::IsPlaying()`; `GameObject` members protected; new `gen_proj.bat`. |
| 2026-11-28 | JSON scene loading — `ComponentFactory`/`GameObjectFactory` with `Register()` via the `COMPONENT`/`GAMEOBJECT` macros and `Scene`/`Application::RegisterTypes()`; virtual `LoadProperties(json)` for mesh, physics and light components; `Scene::Load` builds objects, transforms, components, glTF children and the main camera from `assets/scenes/scene.sc`; world-space `GameObject` setters used by `PhysicsComponent`; `LoadGLTF` takes a `Scene*`; character spawns at its owner; `Player` built from the scene file. |
| 2026-12-05 | GraphicsAPI as an abstract renderer interface — OpenGL code moved into `OpenGLGraphicsAPI`; `Mesh`/`Texture`/`ShaderProgram` use `uint32_t` handles and go through the API; `VertexElementType` replaces `GL_FLOAT`; no GL headers left in engine headers; `Engine` shares the `Scene` via `shared_ptr` (fixes the double delete on exit). |
| 2026-12-06 | PhysicsAPI as an abstract physics interface — Bullet code moved into `physics/bullet/BulletPhysicsAPI`; `PhysicsManager` removed; `RigidBody`, `Collider` and `KinematicCharacterController` use handles and plain descriptions; fixes the leaked motion states, ghost-pair callbacks and capsule shapes. |
| 2026-12-23 | Audio with miniaudio — `AudioManager`, `Audio`, `AudioComponent` (clips from the scene JSON) and `AudioListenerComponent`; shoot, jump and step sounds on `Player`; `PlayerControllerComponent::OnGround()`; the gun's shoot animation works again. |
