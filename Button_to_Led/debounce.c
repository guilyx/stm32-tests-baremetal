/**
 * @file debounce.c
 * @brief See debounce.h.
 */
#include "debounce.h"

void debounce_init(debounce_t *d, uint32_t window_ms, uint8_t raw, uint32_t now_ms)
{
  d->stable = raw ? 1u : 0u;
  d->last_raw = d->stable;
  d->changed_at = now_ms;
  d->window_ms = window_ms;
}

debounce_event_t debounce_update(debounce_t *d, uint8_t raw, uint32_t now_ms)
{
  raw = raw ? 1u : 0u;
  if (raw != d->last_raw) {
    /* Still bouncing (or a fresh change): restart the window. */
    d->last_raw = raw;
    d->changed_at = now_ms;
    return DEBOUNCE_NONE;
  }
  /* Unsigned subtraction stays correct when the ms counter wraps at 2^32. */
  if (raw != d->stable && (uint32_t)(now_ms - d->changed_at) >= d->window_ms) {
    d->stable = raw;
    return raw ? DEBOUNCE_PRESSED : DEBOUNCE_RELEASED;
  }
  return DEBOUNCE_NONE;
}
