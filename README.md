### Moving and looking

| Key              | What it does                                                     |
| ---------------- | ---------------------------------------------------------------- |
| **W / S**        | Walk forward / backward (relative to where the camera looks)     |
| **A / D**        | Walk left / right                                                |
| **← / →**        | Turn the camera around Batman                                    |
| **↑ / ↓**        | Move the camera up / down (looks down on him / more from behind) |
| **Mouse scroll** | Zoom the camera in / out (distance 2 – 8)                        |
| **Esc**          | Quit                                                             |

- Movement is time-based (`deltaTime`), so the speed is the same at any frame rate.
- Batman turns to face the way he walks. He plays the walking animation while moving and the idle one when he stops.
- You can't walk through walls, the building, the stairs' stone sides, the cat or the chair in room 2. You slide along them instead.

### Interact: **E**

E only works if Batman is **close enough AND facing the object**. Otherwise nothing happens.

| Scene       | Object                                              | Range   | Must face it within | What happens                                                                                                                         |
| ----------- | --------------------------------------------------- | ------- | ------------------- | ------------------------------------------------------------------------------------------------------------------------------------ |
| 1 (outside) | **Door switch** (left of the entrance)              | 2 units | 50°                 | Close-up of the lever flipping, then the camera turns to the entrance and the double doors open (or close). Then the camera returns. |
| 1 (outside) | **Black cat** (in front of the building, left side) | 2 units | 45°                 | Close-up of the cat. She looks around (~3.9 s), then stands still again and the camera returns.                                      |
| 2 (inside)  | **Room door** (one in each room)                    | 2 units | 50°                 | Close-up of the door swinging open (or closed), then the camera returns.                                                             |

While a close-up is playing, Batman can't move and is hidden (the camera is where he stands), and T does nothing.

### Changing scene

| Key / action                       | What it does                                                                                                                                           |
| ---------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------ |
| **T**                              | Switch between scene 1 (outside) and scene 2 (inside), any time. Scene 2 starts in room 1; scene 1 starts at the yard start point facing the building. |
| Walk through the **open entrance** | Goes into scene 2 (open it with the switch first)                                                                                                      |
| Walk into an **open room door**    | Goes to the other room. You arrive in front of that room's door and it closes behind you.                                                              |

### Story

| Key   | What it does                                                                                                                                         |
| ----- | ---------------------------------------------------------------------------------------------------------------------------------------------------- |
| **J** | Joker cinematic: the camera zooms to Batman, he turns around, the Joker is revealed, then a close-up of his face. Movement is locked while it plays. |
