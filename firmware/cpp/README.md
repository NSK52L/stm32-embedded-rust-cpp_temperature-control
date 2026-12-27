# C++ firmware — STM32CubeIDE

This folder contains the C++ implementation targeting STM32F411VETx / STM32F411E-Discovery.

## Toolchain requirements

- STM32CubeIDE with STM32F4 device support
- ARM GNU toolchain supplied by STM32CubeIDE
- STM32F411E-Discovery board and supported ST-LINK/debug connection

## Open and build

1. Launch STM32CubeIDE.
2. Select **File → Import → Existing Projects into Workspace**.
3. Select this `firmware/cpp` directory as the root directory.
4. Select the detected project and finish the import.
5. Confirm the target is STM32F411VETx and review the active build configuration.
6. Build the project.
7. Connect the board and use Run/Debug to program it.

The project contains the STM32CubeIDE metadata, `.ioc` configuration, `Core/`, `Drivers/`, startup assembly and linker scripts. If your local IDE version does not import the metadata cleanly, create a new STM32F411VETx project and migrate the supplied source and configuration files.

## Source organization

- `Core/Src/main.cpp`: application entry point, initialization, main loop, interrupts and `regPID`.
- `Core/Inc/stm_customDriver.hpp`: project-specific C++ peripheral wrapper classes.
- `Core/Src/stm_customDriver.cpp`: STM32 HAL-backed wrapper implementations.
- `Drivers/`: CMSIS and STM32 HAL source and headers.

See `../../docs/comparison/cpp-vs-rust.md` for a detailed comparison with the Rust version.
