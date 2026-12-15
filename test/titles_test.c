// Host test for main/titles.c: names survive renames of the file, edits replace, empty removes.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "titles.h"

static void expect(const char *day, const char *file, const char *want)
{
    char *all = titles_load();
    char got[TITLE_MAX];
    titles_find(all, day, file, got, sizeof got);
    free(all);
    if (strcmp(got, want) != 0) { printf("FAIL %s/%s: got \"%s\" want \"%s\"\n", day, file, got, want); exit(1); }
}

int main(void)
{
    remove("titles_test.txt");
    expect("2026-12-15", "18-42-07.mid", "");

    assert(titles_set("2026-12-15", "18-42-07.mid", "Nocturne, first try"));
    expect("2026-12-15", "18-42-07.mid", "Nocturne, first try");
    expect("2026-12-15", "18-42-07_0093s_0412n.mid", "Nocturne, first try");        // closed
    expect("2026-12-15", "18-42-07_0093s_0412n_star.mid", "Nocturne, first try");   // starred
    expect("2026-12-16", "18-42-07.mid", "");                                       // other day
    expect("2026-12-15", "18-42-0.mid", "");                                        // prefix only

    assert(titles_set("2026-12-15", "09-00-00_0010s_0020n.mid", "Gama C-dur"));
    assert(titles_set("2026-12-15", "18-42-07_0093s_0412n.mid", "Nokturn"));        // replace
    expect("2026-12-15", "18-42-07.mid", "Nokturn");
    expect("2026-12-15", "09-00-00.mid", "Gama C-dur");

    assert(titles_set("2026-12-15", "18-42-07_0093s_0412n_star.mid", ""));          // remove
    expect("2026-12-15", "18-42-07.mid", "");
    expect("2026-12-15", "09-00-00.mid", "Gama C-dur");

    char c[TITLE_MAX];
    titles_clean("  Für\tElise \n  ", c, sizeof c);
    assert(strcmp(c, "Für Elise") == 0);
    titles_clean("abcdefgh\xc5\xbc", c, 10);        // "ż" would be cut in half: drop it
    assert(strcmp(c, "abcdefgh") == 0);
    titles_clean("abc\xe2\x80\x94", c, 7);           // whole "—" fits in 6 bytes
    assert(strcmp(c, "abc\xe2\x80\x94") == 0);

    char j[64];
    titles_json_escape("say \"hi\" \\o/", j, sizeof j);
    assert(strcmp(j, "say \\\"hi\\\" \\\\o/") == 0);

    remove("titles_test.txt");
    printf("titles: all passed\n");
    return 0;
}
