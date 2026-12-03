/* ===========================================================================
 * text_fmt.c - tiny string builders for one display line
 * ======================================================================== */
#include "text_fmt.h"

static uint32_t text_len(const char *dst)
{
    uint32_t i = 0U;
    while ((dst[i] != '\0') && (i < TEXT_COLS)) ++i;
    return i;
}

void text_cat(char *dst, const char *s)
{
    uint32_t i = text_len(dst);
    while ((*s != '\0') && (i < TEXT_COLS)) dst[i++] = *s++;
    dst[i] = '\0';
}

void text_u32(char *dst, uint32_t v)
{
    char tmp[11];
    uint32_t n = 0U;
    char out[11];
    uint32_t k = 0U;

    do
    {
        tmp[n++] = (char) ('0' + (v % 10U));
        v /= 10U;
    } while ((v != 0U) && (n < 10U));

    while (n != 0U) out[k++] = tmp[--n];
    out[k] = '\0';
    text_cat(dst, out);
}

void text_hex(char *dst, uint32_t v)
{
    static const char digits[] = "0123456789ABCDEF";
    char h[11] = {'0', 'x'};
    for (uint32_t i = 0U; i < 8U; i++)
    {
        h[2U + i] = digits[(v >> (28U - (4U * i))) & 15U];
    }
    h[10] = '\0';
    text_cat(dst, h);
}

void text_size(char *dst, uint32_t bytes)
{
    if ((bytes >= 1024U) && ((bytes & 1023U) == 0U))
    {
        text_u32(dst, bytes / 1024U);
        text_cat(dst, "KB");
    }
    else
    {
        text_u32(dst, bytes);
        text_cat(dst, "B");
    }
}

void text_pad(char *dst, uint32_t col)
{
    uint32_t i = text_len(dst);
    do
    {
        if (i >= TEXT_COLS) break;
        dst[i++] = ' ';
    } while (i < col);
    dst[i] = '\0';
}
