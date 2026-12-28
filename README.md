
# ChocoControl 🍫
### Integrated Mechatronic System for Automated Chocolate Preparation

ChocoControl is an engineering project focused on the design and development of an automated chocolate preparation system. It integrates mechanical design, electronic instrumentation, embedded programming, and control strategies to automate key stages of the process.

The system combines material storage, ingredient dosing, weight measurement, mixing, and product transportation into an integrated mechatronic solution.

![ChocoControl](media/terminado.jpeg)
---

## Project Overview

ChocoControl explores the integration of mechanical and electronic subsystems to automate chocolate preparation.

The project includes the design of a dosing mechanism, a weighing system based on a load cell, a mixing mechanism, and a conveyor system for product transportation.

The control architecture uses an ESP32-S3 microcontroller and Arduino-based firmware to manage actuators, process sensor measurements, and coordinate operating sequences.

## Main Features

- Mechanical design of the conveyor, hopper, dosing mechanisms, and mixer.
- Ingredient dosing based on weight measurement.
- Load cell instrumentation using the HX711 amplifier.
- PID-based dosing control development and simulation.
- Servo-actuated mechanisms.
- DC motor control and material transportation.
- Infrared sensing for conveyor operation.
- Electronic schematic design using KiCad.
- Embedded programming and system testing.

## System Architecture

The project is organized into five main subsystems:

| Subsystem | Function |
|---|---|
| Material storage and feeding | Stores and supplies ingredients. |
| Dosing system | Controls the amount of each ingredient. |
| Weighing system | Measures ingredient weight using a load cell and HX711. |
| Mixing system | Combines ingredients through a motorized mechanism. |
| Conveyor system | Transports the prepared product. |

## Technologies and Tools

### Hardware
- ESP32-S3 N16R8
- Load cell
- HX711 load cell amplifier
- DC motors
- Servo motors
- TB6612FNG motor drivers
- Infrared sensor

### Software and Engineering Tools
- Arduino IDE
- C/C++ (Arduino)
- SolidWorks
- KiCad
- CSV experimental data

## Mechanical Design

The mechanical structure was developed using SolidWorks.

The CAD documentation includes:
- Conveyor components and assemblies.
- Hopper and dosing mechanisms.
- Weighing and support structures.
- Mixing mechanism components.
- Assembly drawings and exploded views.
- STEP and IGES exported models.

Explore the `Mechanical_Design/` directory for the available CAD files.

## Electronics

The electronic schematic was developed in KiCad.

The system integrates a microcontroller, motor control circuits, servo actuators, and weight measurement instrumentation.

See `Electronics/KiCad/` for the schematic.

## Embedded Control and Programming

The firmware directory contains development, testing, and simulation programs for different system components.

Main development areas include:

- Motor direction and speed testing.
- HX711 load cell reading and calibration.
- Hopper level measurement.
- PID-based dosing control.
- Conveyor and actuator control.
- Integrated process sequence simulation.

The firmware is organized by subsystem in `Firmware/`.

## PID Control and Experimental Data

A PID control strategy was developed and simulated for the dosing process.

The control approach considers the difference between the target weight and the measured weight to adjust the dosing mechanism.

Experimental measurement data and related development files are available in:

`Data/PID_Experiments/`

## Project Evidence

Photographs and videos document selected stages of the development and testing process.

See the `Media/` directory for available evidence.

## Repository Structure

```text
ChocoControl/
├── Mechanical_Design/
├── Electronics/
├── Firmware/
├── Media/
├── README.md
└── .gitignore
```

## Development Status

This repository documents the design, implementation, testing, and iterative development of ChocoControl.

Some firmware files correspond to individual component tests or simulations, while others document the integration of multiple subsystems.

The repository should be considered an engineering development record rather than a claim that every subsystem has reached final production validation.

## Future Improvements

- Further integration of mechanical and electronic subsystems.
- Refinement of dosing accuracy and PID parameters.
- Validation of repeatability across different operating conditions.
- Optimization of the complete automated preparation sequence.
- Improvement of system monitoring and operator interaction.

## Author

**Mechatronics Engineering Project**

Developed as part of an academic engineering project.

## License

Unless otherwise specified, all rights to the original project documentation, CAD designs, and firmware are reserved by their respective authors.

Please contact the project authors before reusing or distributing original design materials.
