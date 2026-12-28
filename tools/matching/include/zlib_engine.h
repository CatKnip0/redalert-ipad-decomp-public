/* The engine library's zlib takes its memory from the engine, not from the C library. */
#include <stddef.h>
#include <zutil.h>
extern void *PAlloc(unsigned size);
extern void PFree(void *block);
#define malloc(n) PAlloc(n)
#define free(p) PFree(p)

#undef ERR_RETURN
#define ERR_RETURN(strm, err) return (err)
