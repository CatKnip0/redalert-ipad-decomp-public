/* The engine library replaces operator new with one that may return null, so callers test the result. */
#include <stddef.h>
void *operator new(size_t) throw();
void *operator new[](size_t) throw();
void operator delete(void *) throw();
void operator delete[](void *) throw();
