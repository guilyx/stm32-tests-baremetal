#include "check.h"
#include "ringbuf.h"

int main(void)
{
  ringbuf_t rb;
  uint8_t b = 0;
  ringbuf_init(&rb);

  CHECK(!ringbuf_get(&rb, &b));            /* empty */
  CHECK(ringbuf_put(&rb, 'a'));
  CHECK(ringbuf_put(&rb, 'b'));
  CHECK_EQ_LL(ringbuf_count(&rb), 2);
  CHECK(ringbuf_get(&rb, &b) && b == 'a'); /* FIFO order */
  CHECK(ringbuf_get(&rb, &b) && b == 'b');
  CHECK(!ringbuf_get(&rb, &b));

  /* Fill to the brim: all RINGBUF_SIZE slots usable, then overrun is counted. */
  for (uint32_t i = 0; i < RINGBUF_SIZE; i++) {
    CHECK(ringbuf_put(&rb, (uint8_t)i));
  }
  CHECK(!ringbuf_put(&rb, 0xEE));
  CHECK_EQ_LL(rb.overruns, 1);
  CHECK_EQ_LL(ringbuf_count(&rb), RINGBUF_SIZE);
  for (uint32_t i = 0; i < RINGBUF_SIZE; i++) {
    CHECK(ringbuf_get(&rb, &b) && b == (uint8_t)i);  /* the dropped byte never shows up */
  }

  /* Indices wrap at 2^32 without losing data. */
  rb.head = rb.tail = 0xFFFFFFFEu;
  for (uint8_t i = 0; i < 5; i++) {
    CHECK(ringbuf_put(&rb, (uint8_t)(10 + i)));
  }
  CHECK_EQ_LL(ringbuf_count(&rb), 5);
  for (uint8_t i = 0; i < 5; i++) {
    CHECK(ringbuf_get(&rb, &b) && b == 10 + i);
  }
  CHECK_EQ_LL(ringbuf_count(&rb), 0);

  return CHECK_DONE("ringbuf");
}
