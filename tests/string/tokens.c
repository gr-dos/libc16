/* strspn and strtok (docs/spec/string.md) */

#include <string.h>
#include "check.h"

int main(void)
{
    char a[] = "  ab,,c d;";
    char b[] = ";;;";
    char c[] = "x";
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
    return done();
}
