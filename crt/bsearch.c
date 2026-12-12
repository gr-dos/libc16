/* bsearch - libc16 (docs/spec/stdlib.md; C89 7.10.5.1) */

#include <stdlib.h>

void * __cdecl bsearch(const void *key, const void *base, size_t nmemb, size_t size,
                       int (__cdecl *compar)(const void *, const void *))
{
    const char *lo = (const char *)base;
    int c;

    /* The answer, if any, is among the nmemb elements from lo. */
    while (nmemb != 0) {
        const char *mid = lo + (nmemb >> 1) * size;

        c = compar(key, mid);
        if (c == 0)
            return (void *)mid;
        if (c > 0) {
            lo = mid + size;
            nmemb = (nmemb - 1) >> 1;
        } else {
            nmemb >>= 1;
        }
    }
    return NULL;
}
