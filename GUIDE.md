# Asylum Horror – Step-by-Step Build Guide

DMET 502 Project 2 · Deadline **Sat 12 Dec, 11:59 PM**

**Rule for this guide:** every piece of code comes from **learnopengl.com** (the same code your Lab 4 and Lab 5 manuals use). Each step tells you which page to follow and what to change for this game. Nothing else gets added.

---

## 0. The story mapped onto the project requirements

| Story beat | Requirement it covers |
|---|---|
| **Scene 1 – Exterior.** Night. Concrete yard, fence, guard tower, the asylum building | Scene 1: 8+ textured models, ground, boundaries, moonlight |
| You walk to the doors and go in | Scene switch (a key works at any time; walking into the door also switches) |
| **Scene 2 – Interior.** Dark corridors, cells, a medical wing | Scene 2: 8+ *different* models, flashlight, flickering lamps |
| Clues show your partner was here | 4 interactive objects per scene |
| **The bloody room** at the end of Scene 2 | Lighting, blending (blood decals), horror |
| **Clown jumpscare:** "You're too late" | Horror effect, text rendering, sound bonus |

**About the IP:** keep the game *original*. Use the atmosphere you like (a gothic asylum at night, a missing partner, a clown villain), but **don't use models, textures, audio or names taken from the Batman games**. Use a generic clown villain and a generic captured partner (for example, a torn cape and a mask left on the chair). The story stays exactly the same.

### Key map (decide now, put it in your README and video)

| Key | Action |
|---|---|
| W / S / A / D | Move (time-based) |
| Arrow keys | Turn left/right, look up/down |
| E | Interact (only works inside the object's range and angle) |
| 1 / 2 / 3 / 4 | Top / Front / Side / Perspective view buttons (also clickable with the mouse) |
| V | Toggle first person / third person |
| F | Flashlight on/off |
| H | Horror effect toggle |
| N / M | Go to Scene 1 (Exterior) / Scene 2 (Interior), at any time |
| L | Cycle the light intensity (meets "lights change with keys") |
| Esc | Quit |

---

## 1. Project setup (half a day)

**Read:** Getting started → [OpenGL](https://learnopengl.com/Getting-started/OpenGL), [Creating a window](https://learnopengl.com/Getting-started/Creating-a-window), [Hello Window](https://learnopengl.com/Getting-started/Hello-Window)

✅ **Done:** the Lab 4 template's code is in this folder, built with **CMake + MinGW in VS Code**, using the same layout as your 2D project:
```
CMakeLists.txt              builds everything (GLFW + Assimp are downloaded and built from source)
Template/include/           camera.h, shader.h, mesh.h, model.h + glad, KHR, glm
Template/lib/               stb_image.h
Template/src/               main.cpp, glad.c, shaders (.vert/.frag), models/, later textures/, fonts/, audio/
build/                      CMake output + AsylumHorror.exe (ignored by git)
```
- The template's Visual Studio files and `.lib`/`.dll` files were removed: they're MSVC builds that MinGW can't link (same problem your 2D project had with GLFW).
- `CMakeLists.txt` defines **`RESOURCES_DIR`** = the absolute path of `Template/src/`, the same idea as `CHARACTERS_DIR` in your 2D project, so files load no matter where the `.exe` runs from. Load files as `RESOURCES_DIR "model.vert"`.

**What you do:**
1. Open the project folder in VS Code. CMake Tools asks for a kit: pick the **GCC** from MinGW.
2. Build (the first build takes a few minutes because of Assimp), then run **AsylumHorror**.
3. Commit. Commit again after every step: if something breaks the night before the deadline, you can go back to a version that worked.

Where new files go:
- New `.cpp` files → `Template/src/` (picked up automatically, no CMake change needed).
- New headers → `Template/include/`.
- Shaders, models, textures, fonts, sounds → inside `Template/src/` (e.g. `Template/src/models/gate/gate.obj`).

Delete `Template/src/models/backpack` once your own first model loads.

**Template details you'll need later:**
- The template uses **E** for "move down" and **Q** for "move up". You'll remove both in step 2: E becomes *interact*, and the player shouldn't fly.
- `mesh.h` sets the sampler uniforms as **`material.texture_diffuse1`** / **`material.texture_specular1`**, but `model.frag` declares a plain `texture_diffuse1`. It only works by luck (unit 0 is the default). Step 5 fixes this properly.

---

## 2. Render loop, shaders, camera and time-based movement

**Read:** [Shaders](https://learnopengl.com/Getting-started/Shaders) (use `shader_m.h`), [Textures](https://learnopengl.com/Getting-started/Textures), [Transformations](https://learnopengl.com/Getting-started/Transformations), [Coordinate Systems](https://learnopengl.com/Getting-started/Coordinate-Systems), [Camera](https://learnopengl.com/Getting-started/Camera)

1. Your template already has the Camera page's `camera.h` and the `deltaTime` code in `main.cpp`. Read the page anyway so you can explain it in your video.
2. **Time-based movement:** the Camera page computes `deltaTime` every frame and passes it to `camera.ProcessKeyboard(FORWARD, deltaTime)`. That alone meets "speed stays the same at any frame rate".
3. **Arrow keys instead of the mouse:** the page turns the view in `mouse_callback` by calling `camera.ProcessMouseMovement(xoffset, yoffset)`. Call the **same function** from `processInput` when an arrow key is held. Pass a turn speed × `deltaTime` as the offset (left/right changes x, up/down changes y). Don't register the mouse callback for looking around.
4. **Walk on the ground:** the Camera page's exercise is about a "true FPS camera" that can't fly. After `ProcessKeyboard`, set `camera.Position.y` back to eye height (for example 1.7).
5. Test this with a textured cube or plane from the Textures page before you load any models.

---

## 3. Find your assets (do this early: it takes longer than you think)

Rules from the brief: **at least 8 models per scene, no model repeated** (not within a scene, not between scenes), **every model textured**, plus a **player model**.

**Where to find them** (check each license and credit the authors in your README):
- **Sketchfab**: filter by *Downloadable*, many CC-BY models (asylum, hospital, prison, abandoned)
- **Poly Haven**: CC0 textures (concrete, rusty metal, dirty tiles, plaster) and some models
- **Kenney / Quaternius**: free CC0 props
- **Mixamo**: a free human character for the player (export as FBX, static T-pose or idle is fine)
- Night **skybox**: search "night skybox cubemap 6 faces"

**Suggested models**

| Scene 1 – Exterior (night yard) | Scene 2 – Interior (asylum wing) |
|---|---|
| Asylum building facade | Corridor / room shell (walls, floor, ceiling) |
| Chain-link / barbed-wire fence | Hospital gurney / bed |
| **Main gate** ★ | **Wheelchair** ★ |
| **Street lamp** ★ | **Ceiling lamp** ★ |
| **Guard tower with searchlight** ★ | **Cell door / bars** ★ |
| **Abandoned police car / ambulance** ★ | **Old CRT TV / monitor** ★ |
| Concrete barriers | Filing cabinet |
| Barrels / dumpster | Surgical tray / instrument cart |
| Dead tree | Torture chair with straps (bloody room) |
| Bench / sign | Straitjacket / mannequin, chains |
| Concrete ground (textured) | **Clown villain** (only for the jumpscare) |

★ = interactive (4 per scene). Player: one human model, used in both scenes.

**Asset gotchas (these are what waste a day):**
- Prefer **.obj + .mtl + texture images in the same folder**, or **.gltf**. Many FBX files have *embedded* textures, and the learnopengl `Model` class only loads textures from files. Open the model in **Blender** and re-export it as OBJ with external textures.
- Open the `.mtl` and check that `map_Kd` (diffuse) points to a file next to it. A missing texture shows up black.
- Models come in different scales (one in cm, one in m). You'll fix that with each model's scale in its model matrix. Write down each model's scale once you find it.
- Keep polygon counts reasonable (under about 50k triangles per prop), or the frame rate will drop.

---

## 4. Load and place the models (Lab 4)

**Read:** [Assimp](https://learnopengl.com/Model-Loading/Assimp), [Mesh](https://learnopengl.com/Model-Loading/Mesh), [Model](https://learnopengl.com/Model-Loading/Model)

1. Use `mesh.h` and `model.h` exactly as in Lab 4. Load each model once, before the render loop:
   `Model gate("resources/models/exterior/gate/gate.obj");`
2. In the render loop, give **each model its own model matrix** (translate → rotate → scale), as in the Lab 4 snippet, then call `setMat4("model", ...)` and `Draw(shader)`.
3. Arrange the scene so it looks real: fence around the edges, building at the far end, lamps along a path, car parked at an angle, barrels in a corner. "Realistic, not random" is graded.
4. **Ground:** a large plane with a tiling concrete texture. Use `GL_REPEAT` wrapping (Textures page / Lab 5 page 5) and scale the texture coordinates so the concrete doesn't stretch.
5. Tip: store each placed object in a small struct (pointer to Model, position, rotation, scale). Each scene then becomes a list you loop over. You'll need this for scene switching (step 10) and interactions (step 9).

---

## 5. Lighting (Lab 5): the main source of fear

**Read:** [Colors](https://learnopengl.com/Lighting/Colors), [Basic Lighting](https://learnopengl.com/Lighting/Basic-Lighting), [Materials](https://learnopengl.com/Lighting/Materials), [Lighting maps](https://learnopengl.com/Lighting/Lighting-maps), [Light casters](https://learnopengl.com/Lighting/Light-casters), [Multiple lights](https://learnopengl.com/Lighting/Multiple-lights)

Use the **Multiple lights** fragment shader (Lab 5 chapter 6) as your one main shader for all models.

**One important change:** your template's `mesh.h` sets the samplers as `material.texture_diffuse1` and `material.texture_specular1`. So in the Multiple-lights shader, make the `Material` struct hold `sampler2D texture_diffuse1; sampler2D texture_specular1; float shininess;` and use `material.texture_diffuse1` wherever the page uses `material.diffuse` (same for specular). The vertex shader also has to pass `Normal` and `FragPos` (Basic Lighting page / Lab 5 page 3); the template's `model.vert` only passes `TexCoords`. If a model has no specular map, give it a dark grey one (in Blender, or `map_Ks` in the .mtl). Otherwise it samples a leftover texture.

**Lights per scene (each scene has all 3 types):**

| Type | Exterior | Interior |
|---|---|---|
| Directional | Pale blue **moonlight**, very weak | Very faint (moonlight through windows), or almost off |
| Point | Street lamps, the tower's lamp, the car's red/blue siren | Ceiling lamps (some broken), a **red** lamp in the bloody room |
| Spot | **Searchlight** on the tower | **Flashlight** on the player |

- **Flashlight:** the *Light casters* page has exactly this. Set the spotlight's position to `camera.Position` and its direction to `camera.Front` every frame, with soft edges (cutOff 12.5°, outerCutOff 17.5°, Lab 5 page 7).
- **Darkness:** set ambient very low (≈0.02–0.05). Use the **range 13 or 20** attenuation constants from the Lab 5 table for the inside lamps, so light drops off fast and corners stay black.
- **Lights change with keys/automatically:** the *Materials* page animates light colour with `sin(glfwGetTime())` at different speeds. Use that for the police siren and for flickering. Use key **L** to step the intensity.
- **Night sky:** read [Cubemaps](https://learnopengl.com/Advanced-OpenGL/Cubemaps) and draw a night skybox in Scene 1 only.

Check now: each light's effect has to be **clearly visible on the textured models**. Walk around and see whether you can tell the moon, a lamp and the flashlight apart.

---

## 6. Boundaries

Uses only `camera.h` + GLM.

1. Each scene stores a rectangle: `minX, maxX, minZ, maxZ` (inside the fence / inside the walls).
2. After moving, clamp `camera.Position.x` and `.z` into that rectangle with `glm::clamp`.
3. Optional: also block big props (car, gurney) with small boxes. If the new position would land inside one, keep the old position.
4. Bonus sound idea: play a "bump" sound when the clamp actually changes the position.

---

## 7. Player model + first / third person (V)

**Read:** [Camera](https://learnopengl.com/Getting-started/Camera), the *Look At* section

1. Keep a separate **player position** (on the ground). The WASD movement from step 2 moves it.
2. **First person:** camera position = player position + eye height. Don't draw the player model (or draw it slightly behind so you don't see inside it).
3. **Third person (over the shoulder):** camera = player position − `camera.Front` × distance + up × height (+ a small sideways offset along `camera.Right`). Build the view matrix with `glm::lookAt(cameraPos, playerHead, worldUp)`. The upper body has to be visible.
4. Rotate the player model to face where you look: rotate around Y by `-camera.Yaw` (plus whatever offset your model needs to face forward).
5. Draw the player in **every** view, so movement is visible in the top/front/side views too.

---

## 8. View buttons on screen (1 / 2 / 3 / 4 + mouse)

**Read:** [Text Rendering](https://learnopengl.com/In-Practice/Text-Rendering) (FreeType), [Coordinate Systems](https://learnopengl.com/Getting-started/Coordinate-Systems) (orthographic projection), [Hello Triangle](https://learnopengl.com/Getting-started/Hello-Triangle) (a quad with a VAO)

1. **Drawing the buttons:** after the 3D scene, disable the depth test and draw 4 rectangles in screen space with `glm::ortho(0, width, 0, height)`. Put their labels on top with the Text Rendering code: **TOP, FRONT, SIDE, PERSPECTIVE**. Highlight the active one in another colour. The HUD gets its own simple shader, not the lighting shader.
2. **Pressing them:** keys 1–4, and mouse clicks via `glfwSetMouseButtonCallback` + `glfwGetCursorPos`. Remember GLFW's y is measured from the top.
3. **What each view does** (each has to frame the whole scene):
   - **Top:** `glm::lookAt(sceneCenter + (0, H, 0), sceneCenter, (0, 0, -1))`. Use −Z as "up", because looking straight down with up = +Y breaks lookAt.
   - **Front / Side:** lookAt from far in front (or the side) of the scene's center, slightly raised.
   - Use `glm::ortho` here if you want the whole scene to fit exactly. Otherwise a wide perspective works.
   - **Perspective:** goes back to normal play and toggles between your 2 perspective views (first/third person, or normal FOV/wide FOV).
4. WASD keeps moving the player in every view (required). Only the view matrix changes.
5. Inside the building, the ceiling hides everything in the top view. Skip drawing the ceiling model while the top view is active.

---

## 9. Interactions (E): 4 per scene

Each interactive object stores its own:
`position`, `range` (distance), `maxAngle` (degrees), `focusCamPos`, `focusCamTarget`, `animationType`, `state`, `timer`.

**When E is pressed**, check every interactive object in the current scene:
1. **Distance:** `glm::length(obj.position − player.position) < obj.range`
2. **Angle:** `glm::dot(camera.Front, glm::normalize(obj.position − camera.Position)) > cos(maxAngle)`.
   This is **the same test as the spotlight cone** in Lab 5 (theta vs cutOff), so you can explain it in your video.
3. Only if both pass → start the interaction. Otherwise nothing happens (required).

**During the interaction:**
- **Camera fly-to:** over ~1 s, move from the current camera to `focusCamPos` with `glm::mix(start, end, t)`, with `t += deltaTime / duration`. Look with `glm::lookAt(pos, focusCamTarget, up)`. Pick `focusCamPos` close enough that the object **fills most of the screen**.
- **Animation** (use different types, which is mandatory):

| Object | Animation type |
|---|---|
| Gate | **Rotation**: swings open on its hinge (translate to hinge → rotate → translate back) |
| Street lamp | **Colour/light**: lamp turns on, the point light's colour goes from off to warm yellow |
| Searchlight | **Continuous rotation**: sweeps left/right with `sin(glfwGetTime())` |
| Police car | **Colour**: red/blue siren flashing (tint uniform + point light colour) |
| Wheelchair | **Translation**: rolls forward by itself |
| Cell door | **Rotation / translation**: slides open |
| CRT TV | **Colour**: screen flickers through colours. Multiply a `tint` uniform into the final colour, like `objectColor` in Lab 5 chapter 1 |
| Ceiling lamp | **Scaling + swing**: the bulb pulses (scale) and the lamp swings |

- **After ~3 s:** fly the camera back, return to normal movement, and **reset the object** (angle, position, colour and scale back to their starting values). That's required.
- Lock WASD while the camera is flying so it can't fight the player.

---

## 10. Two scenes + switching (N / M)

1. Make a `Scene` struct holding: the list of placed objects, interactive objects, lights, boundary rectangle, spawn point, skybox on/off.
2. `currentScene` is 0 or 1. **N** → exterior, **M** → interior, at any time. Move the player to that scene's spawn point.
3. Also switch when the player walks into the asylum doors in Scene 1 (a small box check). It makes the story flow, and the keys still work at any time.
4. Load all models of both scenes **once at start-up**, so switching is instant.

---

## 11. Horror effect toggle (H)

All three parts are required:

**a) Camera movement:** while horror is on, add a small offset to the camera position before building the view matrix. Use the sum of a few `sin(glfwGetTime() * speed)` terms at different speeds, the same trick the *Materials* page uses for light colour. Add a slight tilt or "breathing" too.

**b) Lights:**
- Point lights flicker: multiply their diffuse by a factor that sometimes drops to near 0.
- The flashlight narrows (`cutOff` shrinks) and dims, and sometimes cuts out for half a second.
- Lamps drift and swing (their position moves with `sin`).
- Shift the colour of everything toward red.

**c) Objects animate by themselves:** the wheelchair creeps forward, the cell door creaks back and forth, the ceiling lamp swings, the TV flickers, the gate rattles. Use slow `sin(glfwGetTime())` rotation/translation, without pressing E.

**Optional but very effective:** [Framebuffers](https://learnopengl.com/Advanced-OpenGL/Framebuffers). Render the scene into a texture and then draw it on a screen quad. The page already shows **grayscale, inversion and kernel effects (blur, edge detection)**. Use grayscale or blur while horror is on, and a one-frame inversion flash for the jumpscare.

---

## 12. The bloody room and the clown jumpscare (the ending)

**Read:** [Blending](https://learnopengl.com/Advanced-OpenGL/Blending), Text Rendering, and Audio (step 13)

**The room** (the last room of Scene 2):
- The torture chair with straps in the middle, chains, the instrument tray, the partner's torn cape and mask on the chair.
- **Blood:** quads with transparent blood-splatter PNG textures on the floor and walls. Follow the *Blending* page: `discard` for fully transparent pixels, or real blending with the transparent quads sorted far to near. Lift each quad slightly off the wall so it doesn't flicker (z-fighting).
- **Lighting:** one dim, flickering **red** point light, short range (Lab 5 range-13 constants). The flashlight is the only white light.

**The jumpscare sequence** (a small state machine with a timer):
1. **Trigger:** the player enters the room's box (first time only).
2. **t = 0:** lock movement. All lights die and the flashlight flickers off. Silence.
3. **t ≈ 1.5 s:** place the **clown model** right in front of the camera, at `camera.Position + camera.Front * 0.8`, rotated to face the camera. Play the scream and laugh sound. Max camera shake. Framebuffer flash (inversion/red).
4. **t ≈ 1.5–4 s:** big red text in the centre: **"YOU'RE TOO LATE."** (Text Rendering).
5. **After that:** fade out, then show an end message ("Press R to restart, N/M to change scene"). The player can still use every key, because switching has to work at any time.

---

## 13. Sound (bonus: 5 different sounds)

**Read:** [2D Game → Audio](https://learnopengl.com/In-Practice/2D-Game/Audio). It uses **irrKlang**: `createIrrKlangDevice()`, `play2D("file.mp3", loop)`.

At least 5: ① footsteps while moving, ② gate/door creak on interaction, ③ boundary bump, ④ background ambience (wind outside, humming inside), ⑤ horror toggle sting, ⑥ jumpscare scream, ⑦ a click on the view buttons. Use free CC0 sounds (freesound.org with a CC0 filter, Pixabay sounds).

---

## 14. Video (2–5 min)

Order: GUC name + logo → course and semester (DMET 502, Winter 2026) → project name → students' names → gameplay with voice-over (description, aim: "find your partner", how to play). Show **every** requirement on camera: both scenes, switching, all 4 view buttons, both perspectives, the 3 light types plus key L, all 8 interactions including the "out of range does nothing" case, boundaries, horror toggle, ending.

---

## Suggested schedule (6 days)

| Day | Goal |
|---|---|
| Sun 6 | Steps 1–2 running; download all assets (step 3) |
| Mon 7 | Step 4: both scenes loaded and arranged; step 6 boundaries |
| Tue 8 | Step 5 lighting + skybox; step 7 player + 1st/3rd person |
| Wed 9 | Step 8 view buttons; step 10 scene switching |
| Thu 10 | Step 9: all 8 interactions |
| Fri 11 | Step 11 horror + step 12 ending + step 13 sound |
| Sat 12 | Bug fixing, record the video, submit **before** 11:59 PM |

## Final checklist

- [ ] 2 scenes, ≥ 8 different textured models each, no model repeated
- [ ] Every model has its own model matrix (translate, rotate, scale)
- [ ] Ground in both scenes, boundaries on all 4 sides
- [ ] WASD + arrows, time-based (`deltaTime`)
- [ ] Player model; first and third person
- [ ] 4 on-screen buttons: Top / Front / Side / Perspective; player can move in every view
- [ ] Directional + point + spot light in shaders, clearly visible; intensity changes (key or automatic)
- [ ] 4 interactive objects per scene: own range + angle + camera, camera fly-to, reset after, several animation types, E does nothing out of range
- [ ] Scene switch by key, any time, any order
- [ ] Horror key: camera shake + light animation + objects moving by themselves
- [ ] (Bonus) 5+ sounds
- [ ] Video 2–5 min in the required order with voice-over
