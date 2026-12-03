/* Example program for plans/tools/e200_image_check.py. */
volatile unsigned counter;
unsigned table[4] = {1, 2, 3, 4};
static const char msg[] = "hello";

unsigned sum(const unsigned *p, int n) {
  unsigned s = 0;
  int i;
  for (i = 0; i < n; ++i)
    s += p[i] * (unsigned)msg[i];
  return s;
}

int main(void) {
  for (;;) {
    counter += sum(table, 4);
    if (counter > 1000)
      counter = 0;
  }
}
