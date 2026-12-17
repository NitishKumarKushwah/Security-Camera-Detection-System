# Security Camera Detection System (Echo Protocol)

[![Unreal Engine](https://img.shields.io/badge/Unreal%20Engine-5.8-blue?logo=unrealengine)](https://www.unrealengine.com/)
[![Language](https://img.shields.io/badge/Language-C%2B%2B%20%2F%20Blueprints-orange?logo=c%2B%2B)](https://isocpp.org/)

**Security Camera Detection System** (built on the **Echo Protocol** Unreal Engine 5.8 project) implements a stealth gameplay loop in **C++**, **Blueprints**, and **UMG**, featuring sweeping security cameras with crouch-aware vision cones, progressive detection meters, linked door lockdowns, interactive hacking terminals with a signal-calibration mini-game, and a live Stealth HUD.

---

## Core Security & Stealth Systems

### 1. Security Camera Detection (`AEchoSecurityCamera`)
- **Sweeping Patrol & Target Tracking:** Smooth yaw sweep (`SweepHalfAngle`, `SweepSpeed`, `EndpointPauseDuration`, downward `CameraPitchAngle`) with optional target tracking (`bTrackSpottedTarget`) when suspicious or alerted.
- **Unobstructed Vision Cone:** Range and FOV checks (`SightRange`, `SightHalfAngle`, `CanSeeTarget`) with line-of-sight occlusion and a crouch stealth multiplier (`CrouchSightMultiplier`, default `0.65`) that reduces detection distance while crouching.
- **Four Camera States (`EEchoCameraState`):**
  - `Patrolling` — Standard sweep (cyan LED/beam).
  - `Suspicious` — Progressive detection filling (`DetectionFillTime`) while target is visible (amber LED/beam).
  - `Alerted` — Full detection reached (`1.0`); triggers `OnCameraAlerted`, holds alert for `AlertHoldDuration`, and locks/closes any `LinkedDoors` (red LED/beam).
  - `Disabled` — Powered down via terminal hack or `SetCameraEnabled(false)` (spotlight off, detection reset).
- **Detection Decay:** Gradually cools down (`DetectionDecayTime`) once the player breaks line of sight.
- **Blueprint Events:** `OnCameraStateChanged`, `OnCameraDetectionChanged`, and `OnCameraAlerted`.

### 2. Hacking Terminals & Mini-Game (`AEchoTerminalActor` / `UEchoHackingWidget`)
- **Terminal States (`EEchoTerminalState`):** `Ready`, `Hacking`, `Hacked`, and `Cooldown`.
- **Signal-Calibration Mini-Game (`WBP_HackingTerminal`):**
  - An oscillating signal bar sweeps across a randomized target zone.
  - Press **Space** / **Enter** (or click **Inject**) while the signal is inside the target zone to clear a stage (`RequiredStages`, `SweepSpeed`, `TargetZoneWidth`).
  - Running out of attempts (`MaxAttempts`) puts the terminal into a temporary lockout (`LockoutDuration`).
- **System Bypass on Success:** Unlocks `LinkedDoors`, disables `LinkedCameras`, and triggers any `AdditionalLinkedTargets` implementing `IEchoInteractable`.

### 3. Doors & Context-Sensitive Interaction (`IEchoInteractable` / `AEchoDoorActor`)
- **Unified Interface (`IEchoInteractable`):** `Interact` and `GetInteractionPromptText` drive context-sensitive prompts (`WBP_InteractionPrompt`) via player sight traces (`InteractionTraceDistance`).
- **Security Doors (`AEchoDoorActor`):** Smooth hinged rotation (`OpenAngle`, `RotationSpeed`), lock/unlock support (`LockDoor`, `UnlockDoor`, `SetDoorOpen`), status indicator light/material, and automatic lockdown integration with `AEchoSecurityCamera`.

### 4. Stealth HUD & Operative Movement (`UEchoStealthHudWidget` / `AEchoProtocolCharacter`)
- **Stealth HUD (`WBP_StealthHUD`):** Displays current operative stance (Standing / Crouched / Sprinting) and the highest active detection progress across cameras in the level.
- **Operative Locomotion:** Enhanced Input support for walking, sprinting (`SprintSpeed`), crouch toggling (reducing camera sight range), and interaction (`IA_Interact`).

---

## Additional Gameplay Variants (Echo Protocol Framework)

The repository also retains the three modular gameplay variants from the base Echo Protocol framework:
- **Combat (`Variant_Combat`):** Multi-stage melee combos, charged attacks, sphere hit traces (`AnimNotify_DoAttackTrace`), checkpoints, and StateTree + EQS enemy AI.
- **Platforming (`Variant_Platforming`):** 3D movement with dash (`AnimNotify_EndDash`), sprint, and crouch toggling.
- **Side-Scrolling (`Variant_SideScrolling`):** 2.5D camera framing (`SideScrollingCameraManager`), multi-jump, wall jump, coyote time, drop-through platforms, and StateTree AI.

---

## Project Structure

```text
EchoProtocol/
├── Config/                              # Engine, Input, Game, and Editor configs
├── Content/
│   ├── AnimStarterPack/                 # Character animation starter assets & mannequin
│   ├── Characters/                      # Mannequin meshes, EchoProtocol_Anim, and ABP_Unarmed
│   ├── ThirdPerson/
│   │   ├── Blueprints/                  # BP_ThirdPersonCharacter, BP_EchoSecurityTerminal
│   │   └── Input/                       # IMC_Default and Input Actions (including IA_Interact)
│   ├── UI/                              # WBP_StealthHUD, WBP_HackingTerminal, WBP_InteractionPrompt
│   ├── Variant_Combat/                  # Combat levels, Blueprints, and AI
│   ├── Variant_Platforming/             # 3D platforming assets and levels
│   └── Variant_SideScrolling/           # 2.5D side-scrolling maps and actors
├── Source/
│   └── EchoProtocol/
│       ├── Public/                      # AEchoSecurityCamera, AEchoTerminalActor, AEchoDoorActor,
│       │                                # AEchoInteractableActor, UEchoHackingWidget, UEchoStealthHudWidget
│       ├── Private/                     # Implementations for security, hacking, door, and HUD classes
│       ├── EchoInteractable.*           # IEchoInteractable interface
│       ├── EchoProtocolCharacter.*      # Third-person operative character (sprint, crouch, interact, HUD)
│       ├── EchoProtocolGameMode.*       # Base game mode
│       ├── Variant_Combat/              # Combat variant C++ module
│       ├── Variant_Platforming/         # Platforming variant C++ module
│       └── Variant_SideScrolling/       # Side-scrolling variant C++ module
├── EchoProtocol.uproject                # Unreal Engine 5.8 project descriptor
└── README.md
```

---

## Controls & Input

Configured with Unreal Engine's **Enhanced Input System** (`IMC_Default` & Input Actions):

| Action | Keyboard / Mouse | Notes |
| :--- | :--- | :--- |
| **Move** | `W` / `A` / `S` / `D` | Standard third-person movement |
| **Look** | Mouse Move | Orbit camera |
| **Jump** | `Spacebar` | Jump |
| **Sprint** | `Left Shift` | Increases speed (`SprintSpeed`) |
| **Crouch** | `Left Ctrl` / `C` | Reduces camera `SightRange` via `CrouchSightMultiplier` |
| **Interact** | `E` | Interact with `BP_EchoSecurityTerminal` or `AEchoDoorActor` (`IA_Interact`) |
| **Hacking: Inject Signal** | `Space` / `Enter` or **Inject** button | Calibrate signal inside target zone (`UEchoHackingWidget`) |
| **Hacking: Abort** | **Abort** button | Exit terminal without triggering lockout |

---

## Getting Started

### Prerequisites
1. **Unreal Engine 5.8**
2. **Visual Studio 2022** (with *Game Development with C++* workload) or **JetBrains Rider**
3. **Git**

### Setup & Launch

1. **Clone the repository:**
   ```bash
   git clone https://github.com/NitishKumarKushwah/Security-Camera-Detection-System.git
   cd Security-Camera-Detection-System
   ```

2. **Generate Visual Studio Project Files:**
   - Right-click `EchoProtocol.uproject` and select **Generate Visual Studio project files**.

3. **Build the Project:**
   - Open `EchoProtocol.sln` in Visual Studio.
   - Select `Development Editor` and `Win64`, then build (`Ctrl + Shift + B`).

4. **Launch in Unreal Editor:**
   - Open `EchoProtocol.uproject` (or press `F5` in Visual Studio) and press **Play (PIE)** to test the security cameras, terminals, doors, and Stealth HUD.

---

## Built With

- **Unreal Engine 5.8** — Game Engine
- **C++20** — Security camera vision/detection, terminal hacking, door locking, and interaction systems
- **UMG (Unreal Motion Graphics)** — `WBP_StealthHUD`, `WBP_HackingTerminal`, and `WBP_InteractionPrompt`
- **Enhanced Input** — Action-based movement, crouch, sprint, and interaction bindings
- **StateTree & GameplayStateTree** — Enemy AI for framework variants

---

## Author

**Nitish Kumar Kushwah**
- GitHub: [@NitishKumarKushwah](https://github.com/NitishKumarKushwah)
