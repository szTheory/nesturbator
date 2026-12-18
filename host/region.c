#include <string.h>

#include "region.h"

/* A PAL territory is named in full by No-Intro; GoodTools uses the single
 * letter E. The approved set is the v25 scope's: Europe, Australia, France,
 * Germany, Italy, Netherlands, Spain, Sweden, PAL and E. A language group such
 * as (En,Fr,De) is ISO 639-1 and matches none of them.
 * Source: https://wiki.no-intro.org/index.php?title=Naming_Convention */
static const char *const pal_tokens[] = {
    "europe",      "australia", "france", "germany", "italy",
    "netherlands", "spain",     "sweden", "pal",     "e",
};

/* ASCII case folding on unsigned char values. tolower is locale-sensitive and
 * undefined for bytes above 127; strcasecmp is not C17. */
static unsigned char fold(unsigned char c)
{
    return (unsigned char)(c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c);
}

static int token_is_pal(const char *token, size_t len)
{
    for (size_t i = 0u; i < sizeof pal_tokens / sizeof pal_tokens[0]; ++i) {
        const char *approved = pal_tokens[i];
        size_t j = 0u;
        while (j < len && approved[j] != '\0' &&
               fold((unsigned char)approved[j]) == fold((unsigned char)token[j]))
            j++;
        if (j == len && approved[j] == '\0')
            return 1;
    }
    return 0;
}

/* Whether one parenthesised group is PAL: at least one token, and every
 * non-empty token approved. Empty tokens and surrounding spaces and tabs are
 * ignored. */
static int group_is_pal(const char *s, size_t len)
{
    size_t i = 0u;
    int any = 0;

    while (i <= len) {
        size_t start, end;
        while (i < len && (s[i] == ' ' || s[i] == '\t'))
            i++;
        start = i;
        while (i < len && s[i] != ',')
            i++;
        end = i;
        while (end > start && (s[end - 1u] == ' ' || s[end - 1u] == '\t'))
            end--;
        if (end > start) {
            any = 1;
            if (!token_is_pal(s + start, end - start))
                return 0;
        }
        if (i < len)
            i++; /* the comma */
        else
            break;
    }
    return any;
}

/* Any complete parenthesised group in the base name that is PAL makes the name
 * PAL. An unclosed group ends the scan. */
static int name_marks_pal(const char *name, size_t len)
{
    size_t i = 0u;

    while (i < len) {
        if (name[i] == '(') {
            size_t j = i + 1u;
            while (j < len && name[j] != ')')
                j++;
            if (j == len)
                break;
            if (group_is_pal(name + i + 1u, j - (i + 1u)))
                return 1;
            i = j + 1u;
            continue;
        }
        i++;
    }
    return 0;
}

int nesturbator_host_region_name_is_pal(const char *content_path)
{
    const char *name;
    size_t len;

    if (content_path == NULL)
        return 0;
    name = content_path;
    for (const char *p = content_path; *p != '\0'; p++) {
        if (*p == '/' || *p == '\\')
            name = p + 1;
    }
    /* Strip an extension only when the last dot follows the last ')'. The region
       group lives inside the parenthesised tag, so a dot before the last ')' is
       part of the title ("Super Mario Bros. (Europe)") and is not an extension.
       Without a ')' the last-dot rule stands, as runner/save.c uses for a .sav
       name; for an extension-less dotted title the two bases can differ, which
       affects only the .sav name, never the region result. */
    len = strlen(name);
    {
        size_t last_paren = 0u;
        int have_paren = 0;
        for (size_t k = 0u; k < len; ++k) {
            if (name[k] == ')') {
                last_paren = k;
                have_paren = 1;
            }
        }
        for (size_t k = len; k > 1u; k--) {
            if (name[k - 1u] == '.' && (!have_paren || k - 1u > last_paren)) {
                len = k - 1u;
                break;
            }
        }
    }
    return name_marks_pal(name, len);
}

/* Whether the image declares a single region: NES 2.0 timing 0 (NTSC) or 1
 * (PAL). The loader resolves the declaration; this only says the name must not
 * apply. A short or malformed image reads no byte and has no declaration.
 * Source: https://www.nesdev.org/wiki/NES_2.0 */
static int declares_single_region(const uint8_t *image, size_t size)
{
    if (image == NULL || size < 16u)
        return 0;
    return image[0] == 'N' && image[1] == 'E' && image[2] == 'S' && image[3] == 0x1au &&
           (image[7] & 0x0cu) == 0x08u && (image[12] & 3u) < 2u;
}

struct nesturbator_host_region_choice
nesturbator_host_region_choose(enum nesturbator_region_preference preference,
                               enum nesturbator_board board, const uint8_t *image, size_t size,
                               const char *name)
{
    struct nesturbator_host_region_choice choice;

    choice.preference = preference;
    choice.source = NESTURBATOR_HOST_REGION_OPTION;
    if (preference != NESTURBATOR_REGION_PREFERENCE_AUTO)
        return choice;
    if (declares_single_region(image, size)) {
        choice.source = NESTURBATOR_HOST_REGION_HEADER;
        return choice;
    }
    /* The FC-GMK board is an explicit NTSC profile; the name is not consulted. */
    if (board == NESTURBATOR_BOARD_FC_GMK) {
        choice.source = NESTURBATOR_HOST_REGION_DEFAULT;
        return choice;
    }
    if (nesturbator_host_region_name_is_pal(name)) {
        choice.preference = NESTURBATOR_REGION_PREFERENCE_PAL;
        choice.source = NESTURBATOR_HOST_REGION_NAME;
        return choice;
    }
    choice.source = NESTURBATOR_HOST_REGION_DEFAULT;
    return choice;
}

const char *nesturbator_host_region_fallback_notice(void)
{
    return "the file name selects PAL, but this cartridge loads only at NTSC; running it at NTSC";
}
