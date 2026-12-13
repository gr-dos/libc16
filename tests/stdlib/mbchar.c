/* The C locale's multibyte functions (docs/spec/stdlib.md) */

#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "check.h"

int main(void)
{
    char s[4];
    char bytes[300];
    wchar_t w[300], wc;
    unsigned i;

    CHECK(MB_CUR_MAX == 1 && sizeof (wchar_t) == 2 && (wchar_t)-1 > 0);

    CHECK(mblen(NULL, 1) == 0 && mbtowc(NULL, NULL, 1) == 0 && wctomb(NULL, 'a') == 0);
    CHECK(mblen("a", 0) == -1 && mblen("", 1) == 0 && mblen("a", 1) == 1);
    wc = 7;
    CHECK(mbtowc(&wc, "a", 0) == -1 && wc == 7);
    CHECK(mbtowc(&wc, "", 1) == 0 && wc == 0);
    CHECK(mbtowc(NULL, "b", 1) == 1);
    for (i = 1; i < 256; i++) {
        s[0] = (char)i;
        s[1] = '\0';
        CHECK(mblen(s, 1) == 1);
        CHECK(mbtowc(&wc, s, 1) == 1 && wc == i);
        s[0] = 0;
        CHECK(wctomb(s, (wchar_t)i) == 1 && (unsigned char)s[0] == i);
    }
    s[0] = 'x';
    CHECK(wctomb(s, 0) == 1 && s[0] == '\0');
    s[0] = 'x';
    CHECK(wctomb(s, 256) == -1 && wctomb(s, 65535U) == -1 && s[0] == 'x');

    /* mbstowcs */
    for (i = 0; i < 255; i++)
        bytes[i] = (char)(i + 1);
    bytes[255] = '\0';
    CHECK(mbstowcs(w, bytes, 300) == 255);
    for (i = 0; i < 255; i++)
        CHECK(w[i] == i + 1);
    CHECK(w[255] == 0);
    w[2] = 9;
    CHECK(mbstowcs(w, "ab", 2) == 2 && w[0] == 'a' && w[1] == 'b' && w[2] == 9);
    CHECK(mbstowcs(w, "ab", 3) == 2 && w[2] == 0);
    w[0] = 9;
    CHECK(mbstowcs(w, "ab", 0) == 0 && w[0] == 9);
    CHECK(mbstowcs(w, "", 5) == 0 && w[0] == 0);

    /* wcstombs */
    w[0] = 'a'; w[1] = 0xff; w[2] = 'c'; w[3] = 0;
    memset(s, '#', sizeof s);
    CHECK(wcstombs(s, w, 4) == 3 && memcmp(s, "a\xff" "c", 4) == 0);
    memset(s, '#', sizeof s);
    CHECK(wcstombs(s, w, 2) == 2 && memcmp(s, "a\xff##", 4) == 0);
    memset(s, '#', sizeof s);
    CHECK(wcstombs(s, w, 3) == 3 && s[3] == '#');
    w[1] = 256;
    memset(s, '#', sizeof s);
    CHECK(wcstombs(s, w, 4) == (size_t)-1 && s[0] == 'a');

    /* boundaries: n of 0 writes nothing; an empty wide string stores
     * only its null; an invalid wide character just past n is not
     * reached; an invalid first one fails before anything is stored */
    w[0] = 'a'; w[1] = 'b'; w[2] = 300; w[3] = 0;
    memset(s, '#', sizeof s);
    CHECK(wcstombs(s, w, 0) == 0 && memcmp(s, "####", 4) == 0);
    CHECK(wcstombs(s, w, 2) == 2 && memcmp(s, "ab##", 4) == 0);
    memset(s, '#', sizeof s);
    CHECK(wcstombs(s, w, 3) == (size_t)-1 && memcmp(s, "ab##", 4) == 0);
    w[0] = 0;
    memset(s, '#', sizeof s);
    CHECK(wcstombs(s, w, 4) == 0 && memcmp(s, "\0###", 4) == 0);
    w[0] = 300;
    memset(s, '#', sizeof s);
    CHECK(wcstombs(s, w, 4) == (size_t)-1 && memcmp(s, "####", 4) == 0);
    w[0] = 65535U;
    CHECK(wcstombs(s, w, 1) == (size_t)-1 && s[0] == '#');

    /* null pointers and empty input: no shift states, so 0 */
    CHECK(mbtowc(NULL, "", 1) == 0);
    CHECK(mblen(NULL, 0) == 0);
    CHECK(mbtowc(NULL, NULL, 0) == 0);
    CHECK(mblen("", 0) == -1);
    return done();
}
