/**
 * @file ringbuf.h
 * @brief Single-producer / single-consumer byte ring buffer. Pure C, host-tested.
 *
 * Made for "UART RX interrupt writes, main loop reads": the ISR only moves
 * `head`, the main loop only moves `tail`, so no lock is needed on a
 * single-core Cortex-M as long as both indices are volatile and the size is a
 * power of two (wrap-around is a mask, and the indices are free-running).
 */
#ifndef RINGBUF_H
#define RINGBUF_H

#include <stdbool.h>
#include <stdint.h>

#define RINGBUF_SIZE 64u  /* must be a power of two */

typedef struct {
  uint8_t data[RINGBUF_SIZE];
  volatile uint32_t head;      /* next write: only the producer (ISR) moves it */
  volatile uint32_t tail;      /* next read: only the consumer (main) moves it */
  volatile uint32_t overruns;  /* bytes dropped because the buffer was full */
} ringbuf_t;

void ringbuf_init(ringbuf_t *rb);
bool ringbuf_put(ringbuf_t *rb, uint8_t byte);   /* producer; false (and counted) when full */
bool ringbuf_get(ringbuf_t *rb, uint8_t *byte);  /* consumer; false when empty */
uint32_t ringbuf_count(const ringbuf_t *rb);

#endif /* RINGBUF_H */
