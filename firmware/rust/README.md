# Rust firmware

This folder contains the Embedded Rust implementation for the STM32F411E-Discovery.

## Toolchain requirements

- Rust stable toolchain installed with `rustup`
- Target `thumbv7em-none-eabihf`
- `probe-rs` available on PATH
- Supported ST-LINK/debug probe and STM32F411E-Discovery board

## Build

From this directory:

```bash
rustup target add thumbv7em-none-eabihf
cargo build
```

## Flash / run

```bash
cargo run
```

The `.cargo/config.toml` supplies the target and runner. Check its probe/chip settings for your exact hardware and probe before running. The first build downloads dependencies from crates.io, so internet access is needed.

## Implementation

The firmware uses `stm32f4` PAC and direct peripheral-register access. See `../../docs/firmware-notes.md` and `../../docs/comparison/cpp-vs-rust.md` for the source-based explanation.
