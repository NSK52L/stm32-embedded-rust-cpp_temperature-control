# STM32 Temperature-Controlled Fan — C++ and Embedded Rust

A temperature-responsive fan controller implemented twice on the **STM32F411E-Discovery**: once in C++ using STM32 HAL with project-specific C++ driver classes, and once in Embedded Rust using the STM32F4 Peripheral Access Crate (PAC) and direct peripheral-register configuration.

This repository keeps both firmware projects together with shared hardware documentation, a source-based language comparison and a static project website.

## Start here

- [Project website]([website/index.html](https://nsk52l.github.io/stm32-embedded-rust-cpp_temperature-control/?utm_source=chatgpt.com)) — overview, closed-loop architecture, firmware, comparison, full demonstration and oscilloscope evidence.
- [C++ vs Rust source comparison](docs/comparison/cpp-vs-rust.md) — comparison grounded in the submitted source code.
- [Hardware pinout and wiring](docs/pinout.md)
- [Rust firmware guide](firmware/rust/README.md)
- [C++ firmware guide](firmware/cpp/README.md)

## Repository structure

```text
.
├── firmware/
│   ├── cpp/                 # STM32CubeIDE C++ project + HAL/custom drivers
│   └── rust/                # Cargo project using STM32F4 PAC
├── docs/
│   ├── comparison/
│   │   └── cpp-vs-rust.md
│   ├── firmware-notes.md
│   └── pinout.md
├── website/
├── media/                   # photos, oscilloscope captures, videos
├── presentation/
└── README.md
```

## Hardware and control principle

- **Controller:** STM32F411E-Discovery, HSI 16 MHz, PLL disabled.
- **Temperature sensor:** LM35 on PA1 / ADC1_IN1.
- **Reference input:** slide potentiometer on PB0 / ADC1_IN8.
- **Fan PWM command:** PA5 / TIM2_CH1 through an external motor driver.
- **Tachometer:** PB4 / TIM3_CH1 input capture.
- **Serial output:** USART2 on PA2/PA3, 9600 baud.
- **Board indicators:** PA0 integrated user button; PD12–PD15 integrated LEDs.

Both firmware versions calculate measured and target temperatures in Celsius, calculate a positive temperature error and apply proportional-only control. The routine is named `regPID`/`reg_pid`, but it does **not** contain integral or derivative action.

```text
Tm = (LM35_raw * 165) >> 11
Tc = 50 + ((20 * POT_raw) >> 12)

if Tm <= Tc:
    PWM_compare = 200
else:
    PWM_compare = min((Tm - Tc) * 800, 16000)
```

The tachometer is used for rotation observation and serial reporting; it is not an additional speed-feedback input to the temperature control law.

## Download, build and run

### Option A — Open the C++ project

Requirements:
- STM32CubeIDE with STM32F4 support and the ARM GNU toolchain.
- STM32F411E-Discovery board and a supported ST-LINK/debug connection.
- Correct external fan driver, 5 V fan supply and common ground.

Steps:
1. Open STM32CubeIDE.
2. Choose **File → Import → Existing Projects into Workspace**.
3. Select `firmware/cpp` as the root directory and import the detected project. If your IDE does not detect the project automatically, create/import a project for STM32F411VETx and use the included `Core`, `Drivers`, `.ioc` and linker files as project content.
4. Confirm the target device and build configuration.
5. Build, connect the board and use **Run/Debug** to flash the firmware.

### Option B — Build and flash the Rust project

Requirements:
- Rust toolchain (`rustup`, `cargo`, `rustc`).
- `probe-rs` installed and available on PATH.
- A supported debug probe connected to the STM32F411E-Discovery.

From the repository root:

```bash
cd firmware/rust
rustup target add thumbv7em-none-eabihf
cargo build
cargo run
```

The `.cargo/config.toml` defines the target and runner. Check the configured chip/probe against your actual setup before flashing. The first build requires an internet connection to download Cargo dependencies.

### Option C — View the website without building firmware

No Rust or STM32 toolchain is required to read the documentation:
1. Extract/download the repository.
2. Open `website/index.html` in a modern browser.
3. Keep the `media/` directory in its repository location so relative image and video references resolve.

> Large media (videos, PNG captures) is stored with Git LFS — see `.gitattributes`. Run `git lfs install` once before cloning or pushing.

For public sharing, push the `main` branch to GitHub and enable **Settings → Pages → Build and deployment → Source: GitHub Actions**. The included `.github/workflows/pages.yml` deploys the repository on each push to `main` (the root `index.html` redirects to `website/index.html`, and the site reads the `media/` folder through relative paths); the resulting site URL is shown in the Pages settings and workflow deployment. The static website uses relative paths and does not require a backend.

## Hardware safety

Do not power the fan directly from an STM32 GPIO. Use a suitable external 5 V supply and motor driver, and connect the supply ground to STM32 ground. Keep all analog inputs within the STM32 permitted voltage range.

## Evidence and limitations

The oscilloscope images show PWM duty-cycle conditions from minimum through 100%. They demonstrate the increasing active fraction of the PWM period. A higher duty cycle generally increases average drive to the fan and is expected to increase fan speed and cooling, but the captures are not calibrated RPM measurements. The firmware reports tachometer period in microseconds and does not convert it into RPM.

## Comparison

See [C++ vs Embedded Rust](docs/comparison/cpp-vs-rust.md) for source-based examples of GPIO, ADC, PWM, control logic, interrupt/shared-state handling and build workflows.

