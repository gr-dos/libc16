/* strspn and strtok (docs/spec/string.md) */

#include <string.h>
#include "check.h"

int main(void)
{
    char a[] = "  ab,,c d;";
    char b[] = ";;;";
    char c[] = "x";
    char d[] = "one two three";
    char e[] = "p,q";
    char f[] = "";
    char g[] = "\x80u\xff\x80v\xffw";
    char h[] = "abc def,g";
    char *t;

    /* strspn */
    CHECK(strspn("", "abc") == 0);
    CHECK(strspn("abc", "") == 0);
    CHECK(strspn("abcde", "cab") == 3);
    CHECK(strspn("aaa", "a") == 3);
    CHECK(strspn("\xff\x80z", "\x80\xff") == 2);

    /* a null pointer before any string */
    CHECK(strtok(NULL, " ") == NULL);

    /* tokens, delimiters changing between calls */
    t = strtok(a, " ,");
    CHECK(t == a + 2 && strcmp(t, "ab") == 0);
    t = strtok(NULL, " ,");
    CHECK(t == a + 6 && strcmp(t, "c") == 0);
    t = strtok(NULL, ";");
    CHECK(t == a + 8 && strcmp(t, "d") == 0);
    CHECK(strtok(NULL, ";") == NULL);
    CHECK(strtok(NULL, ";") == NULL);
    CHECK(a[4] == '\0' && a[5] == ',' && a[7] == '\0' && a[9] == '\0');

    /* only delimiters; an empty delimiter set; a new string */
    CHECK(strtok(b, ";") == NULL);
    t = strtok(c, "");
    CHECK(t == c && strcmp(t, "x") == 0);
    CHECK(strtok(NULL, "") == NULL);

    /* a new string before the previous one is exhausted: the abandoned
     * remainder is left as it was, and the state follows the new one */
    t = strtok(d, " ");
    CHECK(t == d && strcmp(t, "one") == 0);
    t = strtok(e, ",");
    CHECK(t == e && strcmp(t, "p") == 0);
    t = strtok(NULL, ",");
    CHECK(t == e + 2 && strcmp(t, "q") == 0);
    CHECK(strtok(NULL, " ") == NULL);
    CHECK(d[3] == '\0' && strcmp(d + 4, "two three") == 0);

    /* initially empty input, then a null pointer */
    CHECK(strtok(f, " ") == NULL);
    CHECK(strtok(NULL, " ") == NULL);
    CHECK(f[0] == '\0');

    /* delimiters with the high bit set, 0x80 and 0xFF */
    t = strtok(g, "\x80\xff");
    CHECK(t == g + 1 && strcmp(t, "u") == 0);
    t = strtok(NULL, "\xff\x80");
    CHECK(t == g + 4 && strcmp(t, "v") == 0);
    t = strtok(NULL, "\x80\xff");
    CHECK(t == g + 6 && strcmp(t, "w") == 0);
    CHECK(strtok(NULL, "\x80\xff") == NULL);
    CHECK(g[2] == '\0' && g[3] == '\x80' && g[5] == '\0');

    /* an empty delimiter set: the whole rest is one token */
    t = strtok(h, "");
    CHECK(t == h && strcmp(t, "abc def,g") == 0);
    CHECK(strtok(NULL, "") == NULL);
    CHECK(strtok(NULL, " ") == NULL);
    return done();
}
