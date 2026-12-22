#ifndef ANKIF_H
#define ANKIF_H

#include "sthanzi.h"
#include "entrans.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <locale.h>
#include <wchar.h>
#include <wctype.h>
#include <errno.h>

// Checks if the characters is in the CJK range.
bool is_whanzi(const wchar_t c);

// Checks if the character is a character found in pynyin syllables.
bool is_validpywc(const wchar_t c);

// Returns the tone of the character.
int get_pytone_wc(const wchar_t c);

// Returns the tone of a pinyin syllable.
// Defaults to zero in case of NULL ptrs or empty strings.
int get_pytone_wstr(const wchar_t *syllable);

// Returns a ruby tag formatted string with tone classes. e.g.: <ruby class=tone4>例<rt>lì</rt></ruby>
// The returned value must be freed.
char *sprint_rubyf(const char *sentence, const char *pinyin);

// Returns a string formatted for Anki importing.
// The returned value must be freed.
char *sprint_ankif(const char *sentence);

#endif

/*
Your current function has **repeated cleanup blocks**, **unhandled conversion/formatting failures** (like `swprintf` and `wcstombs` returning `(size_t)-1`), **missing newlines in `stderr` messages**, and **potential buffer/logic bugs** that look like errors under bad input.

### 1. Centralize Cleanup (Goto / Single Exit)

Right now, every failure path manually frees a different subset of `wsentence`, `wpinyin`, `py_tokens`, and `woutput`. In C, a single `cleanup:` label at the bottom prevents leaked allocations when new steps or error checks are added.

```c
char *result = NULL;
wchar_t *wsentence = NULL;
wchar_t *wpinyin = NULL;
wchar_t **py_tokens = NULL;
wchar_t *woutput = NULL;

// On any error:
// fprintf(stderr, "...\n");
// goto cleanup;

cleanup:
    free(wsentence);
    free(wpinyin);
    free(py_tokens);
    free(woutput);
    return result;

```

### 2. Check Every Conversion & Formatting Return Value

You check `mbstowcs` for `(size_t)-1` on the length pass, but you don't check:

* The **second `mbstowcs` call** (which can fail with `(size_t)-1` if an invalid multibyte sequence appears).
* **`swprintf`**, which returns a **negative value** if formatting fails or if `temp` is too small.
* **`wcstombs`**, which returns **`(size_t)-1`** on invalid wide characters (meaning `utf8_len + 1` wraps around to `0`, and `malloc(0)` may return `NULL` or a minimal pointer). Always check `utf8_len == (size_t)-1` before `malloc`.

Also add `\n` to your `fprintf(stderr, ...)` calls so diagnostics flush cleanly on line-buffered streams.

### 3. Don't Mask `errno` After Failed Calls

`fprintf` or prior library calls can clobber `errno` if you aren't careful, or `errno` may still hold an old non-zero value from an earlier unrelated call when `malloc` fails (though `malloc` usually sets `ENOMEM`). Capture `int err = errno;` immediately after a failing call when reporting `strerror(err)`, or report `ENOMEM` directly on allocation failure.

### 4. Watch Out for Buffer Overflows & Edge Cases

Two spots can corrupt memory or silently drop text when inputs are unexpected:

* **Unbounded `wcscat` / `wcsncat`:** `woutput` is sized generously, *unless* a sentence has huge runs of characters or long pinyin tokens. Using `wcsncat` with remaining capacity (`output_maxlen - wcslen(woutput) - 1`) or tracking a write cursor `size_t out_i = 0` is safer and faster (since `wcscat` scans from the start of `woutput` every time).
* **Non-matching pinyin-like words in `wsentence`:** In your `else if (is_validpywc(c))` branch, if `wcsncmp(...) != 0`, nothing is appended to `woutput`, yet `sent_i` was already advanced—so ASCII/pinyin-like words in `sentence` that don't match the current token get **silently deleted** instead of copied through. And if `py_tokens[pytkn_i]` is shorter than `nh_len`, `wcsncmp` only compares `nh_len` characters and reads past the null terminator of `py_tokens[pytkn_i]`.

---

### Refactored Example

```c
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

char *sprint_rubyf(const char *sentence, const char *pinyin) {
    if (!sentence || !pinyin) {
        fprintf(stderr, "sprint_rubyf: NULL input pointer\n");
        return NULL;
    }
    if (sentence[0] == '\0' || pinyin[0] == '\0') {
        char *copy = strdup(sentence);
        if (!copy) {
            fprintf(stderr, "sprint_rubyf: strdup failed: %s\n", strerror(ENOMEM));
        }
        return copy;
    }

    char *result = NULL;
    wchar_t *wsentence = NULL;
    wchar_t *wpinyin = NULL;
    wchar_t **py_tokens = NULL;
    wchar_t *woutput = NULL;

    size_t wsent_len = mbstowcs(NULL, sentence, 0);
    if (wsent_len == (size_t)-1) {
        int err = errno;
        fprintf(stderr, "sprint_rubyf: invalid UTF-8 in sentence: %s\n", strerror(err));
        goto cleanup;
    }

    wsentence = malloc((wsent_len + 1) * sizeof(wchar_t));
    if (!wsentence) {
        fprintf(stderr, "sprint_rubyf: alloc failed for wsentence: %s\n", strerror(ENOMEM));
        goto cleanup;
    }
    if (mbstowcs(wsentence, sentence, wsent_len + 1) == (size_t)-1) {
        int err = errno;
        fprintf(stderr, "sprint_rubyf: failed converting sentence to wchar: %s\n", strerror(err));
        goto cleanup;
    }

    size_t wpy_len = mbstowcs(NULL, pinyin, 0);
    if (wpy_len == (size_t)-1) {
        int err = errno;
        fprintf(stderr, "sprint_rubyf: invalid UTF-8 in pinyin: %s\n", strerror(err));
        goto cleanup;
    }

    wpinyin = malloc((wpy_len + 1) * sizeof(wchar_t));
    if (!wpinyin) {
        fprintf(stderr, "sprint_rubyf: alloc failed for wpinyin: %s\n", strerror(ENOMEM));
        goto cleanup;
    }
    if (mbstowcs(wpinyin, pinyin, wpy_len + 1) == (size_t)-1) {
        int err = errno;
        fprintf(stderr, "sprint_rubyf: failed converting pinyin to wchar: %s\n", strerror(err));
        goto cleanup;
    }

    py_tokens = malloc((wpy_len + 1) * sizeof(wchar_t *));
    if (!py_tokens) {
        fprintf(stderr, "sprint_rubyf: alloc failed for py_tokens: %s\n", strerror(ENOMEM));
        goto cleanup;
    }

    int pytkn_count = 0;
    size_t i = 0;
    while (wpinyin[i] != L'\0') {
        while (wpinyin[i] != L'\0' && !is_validpywc(wpinyin[i])) {
            i++;
        }
        if (wpinyin[i] == L'\0') break;

        size_t start = i;
        while (is_validpywc(wpinyin[i])) {
            i++;
        }

        size_t len = i - start;
        py_tokens[pytkn_count++] = &wpinyin[start];
        if (wpinyin[i] == L'\0') break;
        wpinyin[start + len] = L'\0';
        i++;
    }

    size_t output_maxlen = (wsent_len + wpy_len) * 30 + 1024;
    woutput = calloc(output_maxlen, sizeof(wchar_t));
    if (!woutput) {
        fprintf(stderr, "sprint_rubyf: alloc failed for woutput: %s\n", strerror(ENOMEM));
        goto cleanup;
    }

    size_t out_used = 0;
    int pytkn_i = 0;
    size_t sent_i = 0;

    while (sent_i < wsent_len) {
        wchar_t c = wsentence[sent_i];
        wchar_t temp[256];
        int written = 0;

        if (is_whanzi(c)) {
            if (pytkn_i < pytkn_count) {
                written = swprintf(
                    temp, sizeof(temp) / sizeof(wchar_t),
                    L"<ruby class=tone%d>%lc<rt>%ls</rt></ruby>",
                    get_pytone_wstr(py_tokens[pytkn_i]), c, py_tokens[pytkn_i]
                );
                pytkn_i++;
            } else {
                written = swprintf(
                    temp, sizeof(temp) / sizeof(wchar_t),
                    L"<ruby>%lc</ruby>", c
                );
            }
            if (written < 0) {
                fprintf(stderr, "sprint_rubyf: swprintf failed on hanzi at index %zu\n", sent_i);
                goto cleanup;
            }
            if (out_used + (size_t)written >= output_maxlen) {
                fprintf(stderr, "sprint_rubyf: output buffer overflow\n");
                goto cleanup;
            }
            wmemcpy(woutput + out_used, temp, (size_t)written);
            out_used += (size_t)written;
            woutput[out_used] = L'\0';
            sent_i++;
        } else if (is_validpywc(c)) {
            size_t nh_start = sent_i;
            while (sent_i < wsent_len && is_validpywc(wsentence[sent_i])) {
                sent_i++;
            }
            size_t nh_len = sent_i - nh_start;

            if (out_used + nh_len >= output_maxlen) {
                fprintf(stderr, "sprint_rubyf: output buffer overflow\n");
                goto cleanup;
            }
            wmemcpy(woutput + out_used, &wsentence[nh_start], nh_len);
            out_used += nh_len;
            woutput[out_used] = L'\0';

            if (pytkn_i < pytkn_count &&
                wcslen(py_tokens[pytkn_i]) == nh_len &&
                wcsncmp(py_tokens[pytkn_i], &wsentence[nh_start], nh_len) == 0) {
                pytkn_i++;
            }
        } else {
            if (out_used + 1 >= output_maxlen) {
                fprintf(stderr, "sprint_rubyf: output buffer overflow\n");
                goto cleanup;
            }
            woutput[out_used++] = c;
            woutput[out_used] = L'\0';
            sent_i++;
        }
    }

    size_t utf8_len = wcstombs(NULL, woutput, 0);
    if (utf8_len == (size_t)-1) {
        int err = errno;
        fprintf(stderr, "sprint_rubyf: invalid wide char in output: %s\n", strerror(err));
        goto cleanup;
    }

    result = malloc((utf8_len + 1) * sizeof(char));
    if (!result) {
        fprintf(stderr, "sprint_rubyf: alloc failed for result: %s\n", strerror(ENOMEM));
        goto cleanup;
    }

    if (wcstombs(result, woutput, utf8_len + 1) == (size_t)-1) {
        int err = errno;
        fprintf(stderr, "sprint_rubyf: failed converting output to UTF-8: %s\n", strerror(err));
        free(result);
        result = NULL;
        goto cleanup;
    }

cleanup:
    free(wsentence);
    free(wpinyin);
    free(py_tokens);
    free(woutput);
    return result;
}

```

### Bonus: Locale & API Design Tips

* **Locale dependency:** `mbstowcs` and `wcstombs` depend on the active `LC_CTYPE` locale. If the caller hasn't called `setlocale(LC_CTYPE, "")` (or a UTF-8 locale), wide conversions can fail or misclassify characters.
* **Caller-visible errors:** Printing to `stderr` is helpful for debugging, but library callers usually also want a status code or clear contract (for example, distinguishing "invalid input/conversion failure" from "no pinyin needed"). If you want to save or revisit conversations like this later, signing in to a Google Account lets you keep your chat history across sessions.
*/

