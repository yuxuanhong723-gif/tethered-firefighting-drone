# Tethered-Power High-Altitude Firefighting Drone

> 中文版说明见 [README.zh-CN.md](README.zh-CN.md).

Design and implementation of a **high-altitude, fixed-point firefighting drone** that combines **tethered power supply** with a **water-jet module**. The airborne and ground units each use an **ESP32** and exchange control commands via **ESP-NOW**. The RC transmitter can switch the water pump on and off, and a servo switches between three spray modes: **straight jet, 15° spread and 45° spread**. Tethered power allows long hovering times during firefighting.

The archive includes the two ESP32 programs, wiring and program-flow diagrams, the drone's 3D models, project photos and experiment videos, daily logs, paper drafts/templates and the project overview.

## Repository structure

```text
├─ source/
│  ├─ 代码/
│  │  ├─ 发送机上esp32/sketch_jul2a/   # airborne ESP32 (transmitter side) Arduino sketch
│  │  └─ 接收地面esp32/recieve/        # ground ESP32 (receiver side) Arduino sketch
│  ├─ 程序流程图与接线关系图/           # program flow chart and wiring diagram
│  └─ models/
│     ├─ 2d/                           # 2D drawings
│     └─ 3d/                           # SolidWorks models of the firefighting drone (+ zipped original), machined & printed parts (STEP)
├─ figures/
│  ├─ project-photos/
│  └─ experiments/                     # test photos and videos (pump control, spray-mode switching, flight spraying)
├─ drafts/
│  ├─ project-overview/                # system design, technical route, summary
│  └─ logs-and-papers/                 # daily logs, paper draft, references, templates
└─ documents/                          # project demo videos and supplementary material
```

## Before deploying

Check the ESP-NOW peer MAC addresses, the RC PWM channel mapping, the relay's active level and the pump's power-supply safety conditions.

## Tools & technologies

ESP32, Arduino, ESP-NOW, RC PWM input, relay-controlled water pump, servo-actuated spray nozzle, tethered power supply, SolidWorks, STEP.

## Not included (file size limits)

- `archive/工程项目结束后需提交的材料（2026版） (2).zip` (≈319 MB) – original submission package; exceeds GitHub's 100 MB per-file limit. Its contents are already organised in this repository.
