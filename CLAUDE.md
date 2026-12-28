# Autonomous Mobile Robot (AMR) Simulation

## Goal

Build a simulated two-wheeled robot from scratch that:

1. maps an unknown building,
2. drives itself to goals using a path planner I wrote myself,
3. docks precisely using a camera and a printed ArUco marker.

Everything runs in simulation; there is no hardware.

## How to work with me

- **Guide me, don't do it for me.** Give goals, concepts, hints and checkpoints, and let me write the robot code. Don't create or edit project files unless I ask.
- When something breaks, help me reason from the error to the cause. Don't only hand me a fix.
- When reviewing my code, point out real problems directly.
- I know C-style C++ and pointers, but not modern C++ or CMake. Explain new features when they first appear.

## Environment

- Laptop: ASUS ROG Strix G16 with hybrid graphics (Intel integrated + NVIDIA)
- Host: Fedora 45, KDE Plasma
- Container: distrobox named `robotics`, Ubuntu 24.04, created with `--nvidia`
- Container home on the host: `~/distrobox-homes/robotics` (separate from the Fedora home)
- ROS 2 Jazzy with Gazebo Harmonic
- Workspace: `~/amr_workspace` inside the container which is a git repository
- `~/.bashrc` in the container sources ROS and sets `ROS_DOMAIN_ID=7`, which isolates it from other ROS containers on the laptop

All ROS, Gazebo and colcon commands must run **inside the container**.

### Installed

- `ros-jazzy-desktop` (includes RViz), `ros-dev-tools` (includes colcon and rosdep)
- `ros-jazzy-ros-gz`, `ros-jazzy-xacro`, `ros-jazzy-joint-state-publisher-gui`
- `ros-jazzy-ros2-control`, `ros-jazzy-ros2-controllers`, `ros-jazzy-gz-ros2-control`
- `ros-jazzy-navigation2`, `ros-jazzy-nav2-bringup`, `ros-jazzy-slam-toolbox`
- `ros-jazzy-teleop-twist-keyboard`, `ros-jazzy-cv-bridge`, `python3-opencv`, `mesa-utils`
- `liburdfdom-tools` (`check_urdf`), `ros-jazzy-urdf-tutorial` (quick URDF viewing in RViz)

## Current status

This will be updated as we go along.

Setup is done. Stage 1 is next.

The workspace has one empty package, `amr_description` (`ament_cmake`).

## Stages

Work through these in order. Each stage depends on the one before it. Tick the box in the heading when a stage is done.

### [ ] Stage 1: robot model

Write the robot in xacro and view it in RViz. No Gazebo yet.

- Chassis: box, 0.30 x 0.25 x 0.10 m, about 3 kg
- Two driven wheels: radius 0.05 m, width 0.04 m, about 0.3 kg each
- Rear caster: sphere, radius 0.025 m
- Lidar on top, camera at the front
- `base_footprint` is the root frame, at ground level
- `camera_optical_link` is rotated so its z axis points forward

Done when: `check_urdf` (from `liburdfdom-tools`; ROS also ships a copy) shows a valid tree, the wheels touch the ground and roll correctly in RViz, and the work is committed.

### [ ] Stage 2: movement

Spawn the robot in Gazebo, connect the wheels through ros2_control's differential drive controller, and drive from the keyboard. Then write a C++ node that drives in a square.

### [ ] Stage 3: mapping

Add the simulated lidar and build a map with SLAM Toolbox. Write a C++ safety node that stops the robot when an obstacle is too close.

### [ ] Stage 4: navigation

Configure Nav2 and send goals from RViz. No custom code.

### [ ] Stage 5: custom planner

Write several path planners and compare them. Build them in this order:

1. **Dijkstra**
2. **A\***
3. **RRT**
4. **RRT\***

Steps:

1. Define one shared interface (map, start and goal in; path out) that every planner implements.
2. Write Dijkstra and A* as plain C++ and test them on a small hand-typed grid.
3. Wrap A* as a Nav2 global planner plugin and drive the robot with it. **This is the minimum for the stage.**
4. Add RRT and RRT* behind the same interface, then expose them to Nav2 too.
5. Add wall clearance and path smoothing.
6. Compare all four on the same maps (open room, cluttered room, narrow corridor): path length, planning time, cells or samples explored, and closest distance to a wall. Run RRT and RRT* many times per map and report the average and spread, because they are random.

### [ ] Stage 6: vision docking

Nav2 drives the robot to a point roughly 30 cm in front of the dock. From there, detect the ArUco marker on the dock, estimate its position and angle from the camera, and steer the remaining distance using the camera instead of the map. The 30 cm is a starting value to tune: the whole marker must still be visible and in focus at that distance.

## Common commands

```bash
distrobox enter robotics
cd ~/amr_workspace
colcon build --symlink-install    # always from ~/amr_workspace, never from src/
source install/setup.bash
```

## Known traps

- After installing new ROS packages, open a new terminal or run `source ~/.bashrc`. Otherwise commands such as `gz` may not be found.
- Don't add the separate Gazebo (OSRF) apt repository. ROS already supplies the matching Gazebo version.
- Don't install OpenCV with pip. It can conflict with the version `cv_bridge` uses.
- Ubuntu 24.04 ships OpenCV 4.6. The `ArucoDetector` class arrived in 4.7, so use the older function-style ArUco calls.
- To force the NVIDIA GPU, set `__NV_PRIME_RENDER_OFFLOAD=1` and `__GLX_VENDOR_LIBRARY_NAME=nvidia`.
- If a Gazebo or RViz window is black or crashes, try `QT_QPA_PLATFORM=xcb`.
- Many online tutorials target older versions (Gazebo Classic, ROS 2 Humble). Check that instructions match Jazzy and Harmonic.
- Some interfaces changed in Jazzy, including velocity message types (`Twist` and `TwistStamped`) and the Nav2 planner plugin's function signature. Check the installed headers and docs before relying on an example.

When a stage is completed, tick its heading and update "Current status".