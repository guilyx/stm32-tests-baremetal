/**
 * @file ringbuf.c
 * @brief See ringbuf.h.
 */
#include "ringbuf.h"

_Static_assert((RINGBUF_SIZE & (RINGBUF_SIZE - 1u)) == 0u, "RINGBUF_SIZE must be a power of two");

void ringbuf_init(ringbuf_t *rb)
{
  rb->head = 0u;
  rb->tail = 0u;
  rb->overruns = 0u;
}

uint32_t ringbuf_count(const ringbuf_t *rb)
{
  /* Free-running indices: unsigned subtraction is right even after they wrap. */
  return rb->head - rb->tail;
}

bool ringbuf_put(ringbuf_t *rb, uint8_t byte)
{
  uint32_t head = rb->head;
  if (head - rb->tail >= RINGBUF_SIZE) {
    rb->overruns++;
    return false;
  }
  rb->data[head & (RINGBUF_SIZE - 1u)] = byte;
  rb->head = head + 1u;  /* publish only after the byte is stored */
  return true;
}

bool ringbuf_get(ringbuf_t *rb, uint8_t *byte)
{
  uint32_t tail = rb->tail;
  if (rb->head == tail) {
    return false;
  }
  *byte = rb->data[tail & (RINGBUF_SIZE - 1u)];
  rb->tail = tail + 1u;
  return true;
}
