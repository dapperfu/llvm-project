typedef int v2 __attribute__((vector_size(8)));
extern void h(void);
v2 f(v2 a){ register v2 x asm("r14") = a; asm volatile("" : "+r"(x)); h(); asm volatile("" : "+r"(x)); return x; }
