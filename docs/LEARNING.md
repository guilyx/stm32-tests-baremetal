# Learning notes: stm32-tests-baremetal

Five warm-up exercises from 2019, written while I was building a virtual prototype of the STM32F4 at Hiventive. Each one tries one peripheral on the STM32F4-Discovery. After reading this you should be able to:

- bring up a peripheral (clock, pins, NVIC);
- size a timer from the clock tree;
- move bytes from an interrupt to the main loop without losing any;
- explain what the I2C and UART lines actually carry.

## Concept map

```mermaid
flowchart LR
  RCC[Clock tree + RCC<br/>168 MHz, APB1 42 MHz] --> GPIO[GPIO + alternate functions]
  RCC --> TIM[Timers<br/>PSC / ARR maths]
  GPIO --> BTN[Button<br/>debouncing]
  GPIO --> UART[UART<br/>8N1 framing, baud]
  GPIO --> I2C[I2C<br/>Si7021 sensor]
  TIM --> NVIC[Interrupts + NVIC<br/>priorities]
  UART --> NVIC
  NVIC --> VOL[volatile + ring buffer<br/>ISR → main loop]
  I2C --> CONV[Fixed-point conversion<br/>raw code → °C, %RH]
```

| Concept | Where it lives |
| :--- | :--- |
| Clock tree: 8 MHz HSE → PLL → 168 MHz, APB1 ÷4 | [`_initialize_hardware.c` `SystemClock_Config`](../Timer_Helloworld/_initialize_hardware.c#L113-L192) |
| Registers vs HAL: reading `RCC->CFGR` directly | [`Timer_Helloworld/main.c` `MX_TIM6_TIM_Init`](../Timer_Helloworld/main.c#L72-L105) |
| Timer prescaler / ARR maths | [`timer_math.c`](../Timer_Helloworld/timer_math.c), [`tests/test_timer_math.c`](../tests/test_timer_math.c) |
| Peripheral bring-up: clock, pins, NVIC | [`stm32f4xx_hal_msp.c`](../Uart_IT/stm32f4xx_hal_msp.c#L90-L121) (one per project) |
| Interrupt → `volatile` → main loop | [`Timer_Helloworld/main.c`](../Timer_Helloworld/main.c#L26-L70) |
| Ring buffer between UART ISR and main | [`ringbuf.c`](../common/src/ringbuf.c), [`Uart_IT/main.c`](../Uart_IT/main.c#L35-L74) |
| Debouncing | [`debounce.c`](../Button_to_Led/debounce.c), [`tests/test_debounce.c`](../tests/test_debounce.c) |
| I2C transactions with the Si7021 | [`si7021.c`](../Temp_Hum_Sensor/si7021.c), [`si7021.h`](../Temp_Hum_Sensor/si7021.h) |
| Raw sensor code → physical units | [`si7021_conv.c`](../Temp_Hum_Sensor/si7021_conv.c), [`tests/test_si7021_conv.c`](../tests/test_si7021_conv.c) |

## What the 2019 code got wrong (and this refresh fixed)

Every one of these is a classic, which is why they are kept here:

- **Clocks never enabled.** `__HAL_RCC_GPIOA_CLK_ENABLE()` was commented out, and every `stm32f4xx_hal_msp.c` was ST's empty template. Nothing turned on the UART/I2C/TIM clocks or set the pins' alternate functions.
- **Timer sized for the wrong clock.** `PSC = 16000 - 1, ARR = 2000` means 2 s at 16 MHz. TIM6 really runs at 84 MHz here, so it fired every 0.38 s.
- **Polling a counter for equality.** `if (counter == 500)` either fires many times in a row or misses the value entirely.
- **UART used from two contexts at once.** The timer ISR and `main()` both called `HAL_UART_Transmit` on the same handle. Blocking transmits also sat inside RX callbacks.
- **Wrong or magic IRQ names.** `UART4_IRQHandler` served `huart2`, which was an USART2 handle. `HAL_NVIC_EnableIRQ(52)` used a raw number. Eight unrelated IRQs were enabled in `Button_to_Led`.
- **I2C address not shifted.** HAL wants `0x40 << 1`. The old macro `0x40 | 0x01` also had no parentheses.
- **Negative temperatures and low humidity broke the maths.** The temperature went through `uint32_t`, and humidity was computed in unsigned arithmetic, so it wrapped below 6 %. `"%u.%u"` printed 23.05 °C as `23.5`.
- **NUL bytes on the wire.** `sizeof("text")` counts the terminator.
- **`si7021.h` was missing**, so `Temp_Hum_Sensor` could not have compiled from this repo alone.

## Flashcards

<details>
<summary><b>Q:</b> TIM6 runs off APB1, which is 42 MHz. Why does the timer count at 84 MHz?</summary>

**A:** On STM32F4, if an APB prescaler is not 1, the timers on that bus get **twice** the bus clock (RM0090, clock tree). Here APB1 = 168 MHz ÷ 4 = 42 MHz, so timer clock = 84 MHz. `timer_kernel_clock_hz()` in `timer_math.c` encodes the rule, and `Timer_Helloworld/main.c` reads the real prescaler from `RCC->CFGR`.
</details>

<details>
<summary><b>Q:</b> Worked example: pick PSC and ARR for a 1 s period on an 84 MHz timer.</summary>

**A:** Period = (PSC + 1) × (ARR + 1) ÷ f. One second is 84 000 000 counts, and both factors must fit in 16 bits (≤ 65 536).

- Easy split: PSC = 8399 gives a 10 kHz tick; then ARR = 9999.
- Finest split: `timer_config_for_period_us()` looks for the smallest divider ≥ 84 000 000 ÷ 65 536 ≈ 1282 that divides exactly. That is **1344**, so PSC = 1343 and ARR = 62 499.

`tests/test_timer_math.c` checks it.
</details>

<details>
<summary><b>Q:</b> Spot the bug: <code>if (__HAL_TIM_GET_COUNTER(&htim6) == 500) send("hello");</code> in the main loop.</summary>

**A:** At 5250 counts/s, the counter sits on 500 for about 190 µs. That is thousands of loop iterations, so "hello" goes out many times. With a slower loop it can also jump past 500 and never print. Compare a timer value only with `>=` and a "done" flag. Better still, use the update interrupt, as `Timer_Helloworld` now does.
</details>

<details>
<summary><b>Q:</b> What three things must happen before a UART pin toggles on real silicon?</summary>

**A:**
1. Enable the peripheral clock (`__HAL_RCC_USART2_CLK_ENABLE()`).
2. Enable the GPIO port clock.
3. Put the pins in alternate-function mode with the right AF number (AF7 for USART2 on PA2/PA3, AF8 for UART4 on PC10/PC11).

For interrupts, also set a priority and enable the line in the NVIC. HAL calls `HAL_UART_MspInit()` from `HAL_UART_Init()` for exactly this. In 2019 that function was empty in this repo.
</details>

<details>
<summary><b>Q:</b> Registers vs HAL: what does <code>__HAL_RCC_GPIOA_CLK_ENABLE()</code> write?</summary>

**A:** It sets bit `GPIOAEN` in `RCC->AHB1ENR`, then reads it back so the write completes before the next access. Writing it by hand is one line: `RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;`. The HAL is a thin layer over registers like this. `Timer_Helloworld` mixes both: HAL for TIM6, a direct read of `RCC->CFGR & RCC_CFGR_PPRE1` for the APB1 divider.
</details>

<details>
<summary><b>Q:</b> Why is <code>ticks_pending</code> in <code>Timer_Helloworld/main.c</code> <code>volatile</code>?</summary>

**A:** The ISR writes it and `main()` reads it in a loop. Without `volatile`, the compiler may see that nothing in the loop changes it, read it once and spin forever. `volatile` forces a real load each time. It does not make `x++` atomic. That is fine here because only the ISR writes, and a 32-bit aligned load in `main()` is a single instruction on Cortex-M.
</details>

<details>
<summary><b>Q:</b> NVIC: the UART IRQ is priority 5 and SysTick is 15. What happens if the UART ISR calls <code>HAL_Delay(10)</code>?</summary>

**A:** It hangs. Lower number = more urgent, so SysTick (15) cannot preempt the UART ISR (5). `HAL_GetTick()` stops counting and `HAL_Delay` never returns. The same applies to the timeout inside `HAL_UART_Transmit`. That is why every callback here only queues data or sets a flag.
</details>

<details>
<summary><b>Q:</b> How do the UART RX interrupt and <code>main()</code> share bytes without a lock?</summary>

**A:** A single-producer/single-consumer ring buffer (`common/src/ringbuf.c`):

- The ISR writes the byte first, then advances `head`.
- `main()` reads, then advances `tail`.
- Each side writes only its own index, so a half-done update is never visible.
- Indices run freely and wrap at 2³². `head - tail` is still the count, and a power-of-two size turns the wrap into a mask.
</details>

<details>
<summary><b>Q:</b> What happens to interrupt-driven RX after an overrun error if you have no <code>HAL_UART_ErrorCallback</code>?</summary>

**A:** An overrun (ORE) means a byte arrived before the last one was read. HAL clears the flag, aborts the transfer and calls `HAL_UART_ErrorCallback`. If nothing re-arms `HAL_UART_Receive_IT` there, the UART never receives again. Both IT projects now re-arm in the error callback.
</details>

<details>
<summary><b>Q:</b> UART framing: what is on the wire for one byte at 115200 8N1, and how much clock error can it take?</summary>

**A:**
- The frame is a start bit (low), 8 data bits LSB first, and a stop bit (high): 10 bit times = 86.8 µs.
- The receiver resyncs on every start edge, so error only adds up over one frame. Half a bit over 10 bits allows roughly ±5 % total mismatch in theory. In practice, aim for under about 2 % per side.
- The baud rate is derived from PCLK, so changing the clock tree changes it. HAL recomputes BRR in `HAL_UART_Init()`.
</details>

<details>
<summary><b>Q:</b> Why does the Si7021 driver pass <code>0x80</code> to HAL when the datasheet says the address is <code>0x40</code>?</summary>

**A:** I2C sends a 7-bit address followed by one R/W bit. STM32 HAL expects the 7-bit address already shifted into bits 7..1 and fills in bit 0 itself. So you pass `0x40 << 1 = 0x80` for both reads and writes. Passing `0x40` would talk to address `0x20`, and the sensor would never ACK. See `SI7021_I2C_ADDR` in `si7021.h`.
</details>

<details>
<summary><b>Q:</b> Why are the I2C pins open-drain with pull-ups?</summary>

**A:** SDA and SCL are shared lines. Any device may pull them low, and nobody drives them high: the pull-ups do. This lets the slave ACK, stretch the clock and arbitrate without short-circuiting the master. `GPIO_MODE_AF_OD` in `HAL_I2C_MspInit`. The MCU's internal pull-ups (~40 kΩ) are weak, so real boards usually add ~4.7 kΩ.
</details>

<details>
<summary><b>Q:</b> Convert Si7021 code 26214 to °C with integers only.</summary>

**A:** The datasheet formula is T = 175.72 × code ÷ 65536 − 46.85. In hundredths of a degree that is (17572 × code + 32768) >> 16 − 4685. Adding 32768 rounds instead of truncating. (17572 × 26214 + 32768) >> 16 = 7029, so the result is 2344 = **23.44 °C**. No float, no libm. `si7021_temp_centi()` does this and the tests check it.
</details>

<details>
<summary><b>Q:</b> What breaks when you print centi-degrees with <code>"%u.%u", t / 100, t % 100</code>?</summary>

**A:** There are two bugs:

- 2305 prints as `23.5` because the fraction needs `%02u`.
- Negative values print garbage because they are unsigned.

Format the magnitude and add the sign yourself: −50 must read `-0.50`. `si7021_format_centi()` handles both, and `test_si7021_conv.c` checks `23.05`, `-0.50` and `-46.85`.
</details>

<details>
<summary><b>Q:</b> Why debounce, and what does <code>debounce_update()</code> do differently from <code>HAL_Delay(500)</code>?</summary>

**A:** A mechanical contact bounces for a few ms, so one press reads as several. The 2019 code sampled every 500 ms: that is slow, and it still misses short presses. `debounce_update()` accepts a new level only once it has been stable for 20 ms, then emits one PRESSED or RELEASED event. It never blocks. The time comparison `now - changed_at >= window` uses unsigned subtraction, so it survives the tick counter wrapping after about 49.7 days (tested).
</details>

<details>
<summary><b>Q:</b> <i>Embedded interview:</i> what's wrong with <code>#define ADDR_READ 0x40 | 0x01</code>?</summary>

**A:** There are no parentheses. `ADDR_READ & 0xFE` expands to `0x40 | (0x01 & 0xFE)` = `0x40`, not what you meant. Always wrap macro bodies (and arguments) in parentheses, or use `static const` / `enum`. This repo had that exact macro in `si7021.c`.
</details>

<details>
<summary><b>Q:</b> <i>Embedded interview:</i> <code>uint8_t b = 0x80; uint32_t x = b << 24;</code>, is that fine?</summary>

**A:** No. `b` is promoted to `int` before the shift, and `0x80 << 24` overflows a signed 32-bit int: that is undefined behaviour. Cast first: `(uint32_t)b << 24`. `_read_id()` in `si7021.c` had this; UBSan in `make test` catches this class of bug on the host.
</details>

### Open questions (not verified on hardware)

- `si7021_read_id()` reads 4 bytes per ID command. The Si7021 datasheet describes the electronic-ID reads as returning ID bytes interleaved with CRC bytes, so this may be mixing CRCs into the serial number. Check it against the datasheet before trusting the ID.
- The LED is on **PA9**, but the Discovery board's own user LEDs are PD12–PD15. PA9 may have been an external LED, or one the virtual prototype mapped. Not checked.
- UART4 was moved to PC10/PC11 because PA0, its other option, is the user button. The 2019 code never set UART4's pins, so the intended pins are unknown.

## Try it yourself

1. **Blink at exactly 2 Hz.** Change `TICK_PERIOD_US` in `Timer_Helloworld` and add a test case for the PSC/ARR it picks.
   <details><summary>Hint</summary>500 000 µs at 84 MHz is 42 000 000 counts. Work out the smallest divider ≥ 641 that divides it, then check with `make test`.</details>
2. **Echo.** In `Uart_IT`, send each received byte back instead of counting to 3.
   <details><summary>Hint</summary>Drain the ring buffer in `main()` and call `HAL_UART_Transmit` there, never in the callback.</details>
3. **Button on EXTI.** Replace polling in `Button_to_Led` with an `EXTI0` interrupt on PA0, and keep the debounce.
   <details><summary>Hint</summary>`GPIO_MODE_IT_RISING_FALLING`, `HAL_NVIC_EnableIRQ(EXTI0_IRQn)`, an `EXTI0_IRQHandler` that calls `HAL_GPIO_EXTI_IRQHandler`. The ISR stores a timestamp; `debounce_update()` still runs in the loop.</details>
4. **Check the CRC.** Read 3 bytes after a humidity measurement (MSB, LSB, checksum) and verify the CRC-8 the Si7021 sends.
   <details><summary>Hint</summary>Write `si7021_crc8()` in `si7021_conv.c` so it is pure, and test it on the host first. Take the polynomial from the datasheet.</details>
5. **Make it link.** Create a fresh STM32CubeIDE project for the STM32F407VG and drop in one folder plus `common/`. Flash it to a Discovery board.
   <details><summary>Hint</summary>Cube generates the startup file, linker script and `SystemClock_Config`. Delete `_initialize_hardware.c` and `_write.c`, and call `HAL_Init()` + `SystemClock_Config()` at the top of `main()`.</details>

## Go deeper

- ST **RM0090** reference manual (STM32F405/407/415/417/427/437/429/439): RCC, GPIO, basic timers, USART, I2C chapters.
- ST **UM1725**, _Description of STM32F4 HAL and low-layer drivers_.
- Silicon Labs **Si7021-A20 datasheet**: I2C commands, conversion formulas, measurement times.
- NXP **UM10204**, _I²C-bus specification and user manual_.
- Joseph Yiu, _The Definitive Guide to ARM Cortex-M3 and Cortex-M4 Processors_: NVIC, exception priorities.
- Elecia White, _Making Embedded Systems_ (O'Reilly): interrupts, debouncing, ring buffers.
