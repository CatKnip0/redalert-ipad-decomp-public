/* The game's own zlib takes its memory and copies from the game, not from the C library. */
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
#include <zutil.h>
extern void *AllocArrayZeroed(unsigned size, unsigned count);
extern void FreeArray(void *block);
extern void *PMemCopy(void *to, const void *from, size_t size);
#define malloc(n) AllocArrayZeroed(1, n)
#define free(p) do { if (p) FreeArray(p); } while (0)
#define memcpy PMemCopy
extern __attribute__((visibility("hidden"))) voidpf zcalloc(voidpf, unsigned, unsigned);
extern __attribute__((visibility("hidden"))) void zcfree(voidpf, voidpf);
#ifdef __cplusplus
}
#endif
