/**
 * @file debounce.h
 * @brief Non-blocking button debounce. Pure C, host-tested in tests/.
 *
 * Feed it the raw pin level and the current time (e.g. HAL_GetTick()) as often
 * as you like. A new level is accepted only after it has stayed the same for
 * the whole window; then you get exactly one PRESSED or RELEASED event.
 */
#ifndef DEBOUNCE_H
#define DEBOUNCE_H

#include <stdint.h>

typedef enum {
  DEBOUNCE_NONE = 0,
  DEBOUNCE_PRESSED,
  DEBOUNCE_RELEASED,
} debounce_event_t;

typedef struct {
  uint8_t stable;       /* accepted level: 1 = pressed */
  uint8_t last_raw;     /* last level read from the pin */
  uint32_t changed_at;  /* time last_raw last changed */
  uint32_t window_ms;
} debounce_t;

void debounce_init(debounce_t *d, uint32_t window_ms, uint8_t raw, uint32_t now_ms);
debounce_event_t debounce_update(debounce_t *d, uint8_t raw, uint32_t now_ms);

#endif /* DEBOUNCE_H */
