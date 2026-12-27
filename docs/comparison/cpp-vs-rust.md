# C++ vs Embedded Rust — source-based comparison

This comparison is based on the submitted source trees: `firmware/cpp/Core/Src/main.cpp`,
`firmware/cpp/Core/Inc/stm_customDriver.hpp`, `firmware/cpp/Core/Src/stm_customDriver.cpp`,
and `firmware/rust/src/main.rs`.

## At a glance

| Concern | C++ implementation | Rust implementation |
|---|---|---|
| Peripheral access | STM32 HAL (`HAL_GPIO_*`, `HAL_ADC_*`, `HAL_TIM_*`, `HAL_UART_*`) wrapped by project-specific C++ classes | `stm32f4` PAC peripheral singleton and direct register reads/writes |
| Project structure | STM32CubeIDE project, `Core/`, `Drivers/`, `.ioc`, linker scripts | Cargo package, `src/main.rs`, `.cargo/config.toml`, `memory.x` |
| GPIO abstraction | `stm_gpiogr` stores a `GPIO_TypeDef*`; methods configure/read/write/toggle pins | GPIO registers are configured directly through PAC peripheral fields |
| ADC sequence | `stm_adc_group` wraps `ADC_HandleTypeDef`; scan/discontinuous sequence; interrupt reads LM35 then potentiometer | ADC1 registers configured for scan/discontinuous conversion; EOC interrupt alternates channels 1 and 8 |
| PWM | `stm_pwmtimer` inherits from `stm_basetimer`; HAL timer configuration and `setdutycycle()` | TIM2 registers configured directly; control output written to `CCR1` |
| Tachometer | `FanTachometer` inherits from `stm_basetimer`; HAL input capture and interrupt | TIM3 input-capture registers and interrupt; period stored in atomic state |
| UART | `stm_uart` wraps `UART_HandleTypeDef` and calls `HAL_UART_Transmit` | USART2 registers configured directly; transmit routine writes data through peripheral registers |
| Shared state / interrupt communication | `volatile` variables and HAL/STM32 interrupt handlers | `AtomicBool`, `AtomicU16`, `AtomicU32`, and a `cortex_m::interrupt::Mutex` for shared GPIO access |
| Language-level organization | C++ classes, constructors, inheritance, methods and references/pointers | Rust functions, modules if separated, ownership rules and atomics; current application is primarily one `main.rs` |

## Concrete source examples

### 1. GPIO abstraction

C++ (`stm_customDriver.hpp`):

```cpp
class stm_gpiogr {
private:
    GPIO_TypeDef* _port;
public:
    stm_gpiogr(GPIO_TypeDef* port) : _port(port) {}
    void stm_init(uint16_t pins, uint32_t mode,
                  uint32_t alternate = 0,
                  uint32_t pull = GPIO_NOPULL,
                  uint32_t speed = GPIO_SPEED_FREQ_MEDIUM);
    void stm_toggle(uint16_t pins);
};
```

The C++ design encapsulates a GPIO port pointer and exposes methods. The application creates objects such as `stm_gpiogr leds(GPIOD)` and calls `leds.stm_init(...)`.

Rust (`src/main.rs`) accesses PAC peripherals directly. For example, it modifies `GPIOA.moder`, `GPIOA.pupdr`, `GPIOA.afrl`, and `GPIOD.bsrr` to configure pin modes, alternate functions, pulls and output states.

**Design distinction:** C++ adds a project-defined object-oriented wrapper around HAL; Rust uses the PAC register interface directly in the application.

### 2. ADC acquisition

C++ declares:

```cpp
stm_adc_group adc01(ADC1, ADC_CHANNEL_1, ADC_CHANNEL_8);
```

Its `init()` method configures the HAL ADC handle for a two-channel scan/discontinuous sequence. The ADC interrupt reads the first conversion into `LM35`, starts the next conversion, then stores the potentiometer result in `pot` and sets `sem`.

Rust configures ADC1's `CR1`, `CR2`, `SMPR2`, `SQR1` and `SQR3` registers. `SQR3` selects channel 1 followed by channel 8. The ADC interrupt uses an atomic phase flag to distinguish the LM35 conversion from the potentiometer conversion, then marks the pair as ready.

### 3. PWM actuation

C++ creates `stm_pwmtimer timer2pwm(TIM2)`, initializes it with `pwminit(...)`, starts channel 1, and later calls:

```cpp
timer2pwm.setdutycycle(TIM_CHANNEL_1, mli);
```

The custom class is built on `stm_basetimer` and uses the STM32 HAL timer handle.

Rust configures TIM2 directly: `PSC = 1`, `ARR = 16_000`, PWM mode 1 on channel 1, and writes the controller output to `TIM2.CCR1`.

Both source trees use PA5 / TIM2_CH1 for the fan-driver PWM command.

### 4. Control law

Both applications contain a routine named `regPID` / `reg_pid` with proportional-only behavior. In the C++ source:

```cpp
uint16_t regPID(uint32_t Tmm, uint32_t Tcc)
{
    uint16_t kp = 800;
    if (Tmm <= Tcc) return 200;

    uint32_t result = (Tmm - Tcc) * kp;
    if (result > 16000) return 16000;
    return (uint16_t)result;
}
```

The Rust source implements the same policy in its `reg_pid` routine: minimum compare value 200 when measured temperature is at or below the target; otherwise scale the positive error by `Kp = 800` and saturate at 16,000.

**Terminology:** despite the routine name, neither implementation in the supplied source implements integral or derivative terms. Describe it as proportional control (P-control), not a full PID controller.

### 5. Interrupt and shared-state approach

The C++ source declares shared values such as `LM35`, `pot`, `sem`, `degCK` and `tach_period` as `volatile`, then updates them in interrupt handlers. HAL macros and handles are used to inspect and clear peripheral interrupt flags.

The Rust source uses atomic types for values shared between the main context and interrupts (`AtomicBool`, `AtomicU16`, `AtomicU32`). It uses a `cortex_m::interrupt::Mutex<RefCell<Option<pac::GPIOD>>>` for shared access to the GPIOD peripheral handle. This makes synchronization intent explicit in the type/API usage; `volatile` and atomics are not interchangeable concepts.

### 6. Build workflow

**C++ / STM32CubeIDE**
1. Install STM32CubeIDE and the STM32F4 toolchain.
2. Open `firmware/cpp` as an existing STM32 project (or import its `.ioc` project configuration if regenerating).
3. Confirm the selected target is STM32F411VETx and the toolchain/linker settings are available.
4. Build the project, connect the board and flash using the IDE debugger/programmer.

**Rust / Cargo**
1. Install Rust using rustup.
2. Install the target: `rustup target add thumbv7em-none-eabihf`.
3. Install `probe-rs` and ensure the debug probe is supported.
4. From `firmware/rust`, run `cargo build`.
5. Flash/run with `cargo run` using the configured `.cargo/config.toml` runner.

The repository includes the source projects and configuration, not a guarantee that every external IDE, compiler, debugger or probe driver is installed on a new computer.

## Shared hardware and behavior

Both implementations target the same STM32F411E-Discovery hardware and use the same pin assignments and maquette documentation. The common hardware reference is in `docs/pinout.md`; photos, pinout image, oscilloscope captures and videos are in `media/`.

The tachometer is an auxiliary measurement/monitoring path. The temperature error drives the fan command; tachometer capture is not used as a speed-feedback term in the temperature controller.
