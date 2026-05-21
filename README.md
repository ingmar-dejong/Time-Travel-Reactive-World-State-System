# Time-Reactive World State System + dev tools

This repository contains a focused Unreal Engine system for switching, resolving, and persisting world state across multiple time periods.

In its current form, the system supports a simple but practical time-travel slice:

- a global active time period such as `Present` or `Future`
- actors that resolve their state based on that time period
- persistent state changes stored on the actor/component layer
- save/load support for the selected world time state
- authoring tools for rules, state definitions, and linked child actors

This is not a full rewind simulation. It is a world-state system for projects where the player moves between authored timelines and the environment must react consistently.

## Problem

Time-travel mechanics often start small:

- a tree exists in the present but is chopped in the future
- a farm is intact in one period and overgrown in another
- an interaction should only exist in a specific timeline

The difficult part is not just swapping visuals. A useful production system also needs to:

- know which time period is currently active
- resolve actors consistently for that period
- remember persistent changes
- restore those changes after save/load
- support parent/child setups where one root state drives multiple linked actors

This repository shows one way to structure that.

## What This Repo Contains

### Core runtime layer

- [`Core/TimeTravelSubsystem.h`](./Core/TimeTravelSubsystem.h)
- [`Core/TimeTravelSubsystem.cpp`](./Core/TimeTravelSubsystem.cpp)
- [`Core/TimeReactiveComponent.h`](./Core/TimeReactiveComponent.h)
- [`Core/TimeReactiveComponent.cpp`](./Core/TimeReactiveComponent.cpp)
- [`Core/TimeReactiveActor.h`](./Core/TimeReactiveActor.h)
- [`Core/TimeReactiveActor.cpp`](./Core/TimeReactiveActor.cpp)
- [`Core/UnchainedOwnSystemSave.h`](./Core/UnchainedOwnSystemSave.h)
- [`Core/UnchainedOwnSystemSave.cpp`](./Core/UnchainedOwnSystemSave.cpp)

### Authoring and support tools

- [`Tools/TimeReactiveRuleSet.h`](./Tools/TimeReactiveRuleSet.h)
- [`Tools/TimeReactiveRuleSet.cpp`](./Tools/TimeReactiveRuleSet.cpp)
- [`Tools/TimeReactiveStateDefinition.h`](./Tools/TimeReactiveStateDefinition.h)
- [`Tools/TimeReactiveStateDefinition.cpp`](./Tools/TimeReactiveStateDefinition.cpp)
- [`Tools/TimeReactiveRootLinkComponent.h`](./Tools/TimeReactiveRootLinkComponent.h)
- [`Tools/TimeReactiveRootLinkComponent.cpp`](./Tools/TimeReactiveRootLinkComponent.cpp)
- [`Tools/TimeReactiveRootFollower.h`](./Tools/TimeReactiveRootFollower.h)
- [`Tools/TimeReactiveTypes.h`](./Tools/TimeReactiveTypes.h)

The `Tools/` folder is important. This system is not only a runtime switch between `Present` and `Future`; it also includes the authoring structures needed to define reusable state behavior and linked state propagation.

## High-Level Architecture

The system is built from four main layers:

1. Global time owner
   `UTimeTravelSubsystem` owns the active world time period.

2. Persistent per-actor state
   `UTimeReactiveComponent` stores the current resolved state, existence flag, persistent flags, and rule set reference.

3. Actor presentation + world interaction
   `ATimeReactiveActor` applies the resolved state to actual actor behavior and presentation.

4. Authoring assets and linking tools
   Rule sets, state definitions, and root-link components determine how actors should resolve and how linked children refresh.

## Core Concepts

### Time period

Defined in [`Tools/TimeReactiveTypes.h`](./Tools/TimeReactiveTypes.h):

- `Present`
- `Future`

The entire world resolves relative to one active period at a time.

### Resolved state

A time-reactive actor does not only know "present" or "future". It resolves to a named state such as:

- intact
- chopped
- ruined
- repaired

That resolved state is stored on `UTimeReactiveComponent` and can map to a `UTimeReactiveStateDefinition`.

### Entity existence

The system can express that an entity should not exist in a given state, rather than only changing its mesh or interaction settings.

### Persistent flag events

The component stores persistent flag changes as events tied to a time period. This makes it possible to author state transitions such as:

- chopped in present
- repaired in future
- interacted with only in one timeline

## How It Works

### 1. The world subsystem owns the active time period

[`Core/TimeTravelSubsystem.cpp`](./Core/TimeTravelSubsystem.cpp) stores `CurrentTimePeriod` and exposes:

- `SetPresent()`
- `SetFuture()`
- `SetCurrentTimePeriod(...)`
- `ResolveAllTimeReactiveActors()`

When the active period changes, the subsystem:

- updates the current period
- persists it to the save object
- re-resolves all time-reactive actors in the world

This makes time switching a world-level operation rather than an isolated actor toggle.

### 2. The current period is persisted in the save object

[`Core/UnchainedOwnSystemSave.h`](./Core/UnchainedOwnSystemSave.h) extends the project save object with:

- `SavedTimePeriod`

[`Core/TimeTravelSubsystem.cpp`](./Core/TimeTravelSubsystem.cpp) syncs the subsystem from that save object on load and writes back to it when the period changes.

That means a save/load cycle restores not just actor flags but also the active time context itself.

### 3. Each actor stores its own timeline state

[`Core/TimeReactiveComponent.h`](./Core/TimeReactiveComponent.h) is the persistent state holder. It stores:

- current time period
- current resolved state
- whether the entity exists
- persistent flags
- saved flag events
- assigned rule set

It also exposes the key operations:

- `ResolveForTime(...)`
- `ResolveForCurrentTime()`
- `ApplyTimeState()`
- `SetPersistentFlag(...)`
- `SetPersistentFlagForTime(...)`

This is the logical core of the system.

### 4. Rules determine which state wins

[`Tools/TimeReactiveRuleSet.h`](./Tools/TimeReactiveRuleSet.h) and [`Tools/TimeReactiveRuleSet.cpp`](./Tools/TimeReactiveRuleSet.cpp) provide reusable rule evaluation for time-reactive state resolution.

A rule set can consider:

- active time period
- persistent flags/events
- state priority
- existence outcomes

That lets the actor resolve to a meaningful named state instead of hardcoding presentation rules directly inside the actor class.

### 5. State definitions describe what a resolved state means

[`Tools/TimeReactiveStateDefinition.h`](./Tools/TimeReactiveStateDefinition.h) defines reusable state assets with properties such as:

- `StateId`
- `DesignerDisplayName`
- `bEntityExists`
- `StaticMesh`
- `bInteractionEnabled`
- per-component presentation overrides

This separates authored content from runtime decision-making:

- rule set decides which state is active
- state definition decides how that state should look and behave

### 6. The actor applies the resolved state to presentation and interaction

[`Core/TimeReactiveActor.cpp`](./Core/TimeReactiveActor.cpp) is responsible for the actual actor-side application:

- resolve on begin play
- resolve on load
- apply state presentation
- apply state interaction
- refresh linked children

This class is where logical state becomes visible world behavior.

### 7. Linked child actors can follow a root time-reactive actor

For multi-actor setups, the repo includes:

- [`Tools/TimeReactiveRootLinkComponent.h`](./Tools/TimeReactiveRootLinkComponent.h)
- [`Tools/TimeReactiveRootFollower.h`](./Tools/TimeReactiveRootFollower.h)

This allows a root actor to drive linked followers. That is useful for setups such as:

- a root farm actor with separate visual/tool/follower actors
- grouped meshes that should react as one timeline entity
- child objects that need root-derived state updates

This avoids duplicating the full rule logic on every related actor.

## Example Use Cases

This architecture fits mechanics such as:

- present/future crop or farm variants
- destroyed vs restored world objects
- interactables that only exist in one timeline
- grouped world-state actors with root/follower relationships
- persistent environmental changes that differ by period

## Integration Pattern

To adapt this system into another Unreal project:

1. Add a world subsystem for active time period management.
   Use a `UWorldSubsystem` like [`Core/TimeTravelSubsystem.h`](./Core/TimeTravelSubsystem.h) as the single source of truth for current time state.

2. Add a persistent component for state resolution.
   Your actors need a component similar to [`Core/TimeReactiveComponent.h`](./Core/TimeReactiveComponent.h) to store resolved state, persistent flags, and rule references.

3. Create a base time-reactive actor.
   A class like [`Core/TimeReactiveActor.h`](./Core/TimeReactiveActor.h) provides a stable place for save IDs, state application, and editor tooling.

4. Define state assets.
   Create `UDataAsset` definitions like [`Tools/TimeReactiveStateDefinition.h`](./Tools/TimeReactiveStateDefinition.h) so designers can author world states without editing code.

5. Define rule sets.
   Create reusable rule assets similar to [`Tools/TimeReactiveRuleSet.h`](./Tools/TimeReactiveRuleSet.h) to decide which state applies under which conditions.

6. Persist the active time period.
   Extend your save object with a field like `SavedTimePeriod` so save/load restores the world in the correct timeline.

7. Add root/follower support where needed.
   If one logical time entity spans multiple actors, use a root-link component and follower interface rather than duplicating full state logic everywhere.

## Example Flow

Example scenario:

- the player switches from `Present` to `Future`
- `UTimeTravelSubsystem` updates the current period
- the subsystem saves that period
- the subsystem resolves all time-reactive actors
- each actor's component evaluates its rule set
- each actor receives a resolved state definition
- the actor updates mesh/visibility/interaction/existence
- linked child actors refresh from the root state

On a later save/load:

- the save object restores `SavedTimePeriod`
- the subsystem syncs from save
- actors/components resolve again for the restored time period
- persistent flag events are replayed

## Why This Design Is Useful

- It separates state logic from visual presentation.
- It supports authored, reusable world-state assets.
- It persists both local state and global time context.
- It scales better than one-off blueprint toggles.
- It supports grouped actors through root/follower relationships.
- It provides editor preview hooks for faster iteration.

## Constraints

- This is a portfolio extract, not a standalone plugin.
- Some project-specific dependencies were anonymized from `Narrative` to `OwnSystem`.
- The repo demonstrates the architecture and implementation pattern, not a complete packaged sample.
- The current time model is intentionally simple: discrete world periods rather than full continuous timeline simulation.

## Where To Start Reading

If you want the shortest path through the code, start with:

- [`Core/TimeTravelSubsystem.cpp`](./Core/TimeTravelSubsystem.cpp)
- [`Core/TimeReactiveComponent.h`](./Core/TimeReactiveComponent.h)
- [`Core/TimeReactiveActor.cpp`](./Core/TimeReactiveActor.cpp)
- [`Tools/TimeReactiveStateDefinition.h`](./Tools/TimeReactiveStateDefinition.h)
- [`Tools/TimeReactiveRuleSet.h`](./Tools/TimeReactiveRuleSet.h)


