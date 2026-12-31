// SPDX-License-Identifier: MIT
// A narrow %l[ pattern describes decoded characters. In particular a
// CP932 trail byte equal to ']' must not terminate the set.
// A wide-to-narrow set consumes the same UTF-16 scalars as its input.
// Same-width conversions continue to compare individual code units.
static constexpr unsigned utf16_set = ~0U;

static unsigned wide_scalar(input text, lr_size_t i, unsigned *value)
{
    unsigned high = unit(text, i);
    if (high >= 0xd800 && high <= 0xdbff) {
        unsigned low = unit(text, i + 1);
        if (low < 0xdc00 || low > 0xdfff)
            return 0;
        *value = 0x10000 + ((high - 0xd800) << 10) + low - 0xdc00;
        return 2;
    }
    if (high >= 0xdc00 && high <= 0xdfff)
        return 0;
    *value = high;
    return 1;
}

static unsigned set_unit(input fmt, lr_size_t i, unsigned cp, unsigned *value)
{
    if (cp == utf16_set)
        return wide_scalar(fmt, i, value);
    if (!cp) {
        *value = unit(fmt, i);
        return 1;
    }
    return lr_decode_scalar(cp, static_cast<const char *>(fmt.data) + i, 4, value);
}

static int in_set(unsigned ch, input fmt, lr_size_t begin, lr_size_t end, unsigned cp)
{
    int invert = unit(fmt, begin) == '^';
    begin += invert;
    while (begin < end) {
        unsigned low, high;
        // The delimiter pass has already validated each unit.
        begin += set_unit(fmt, begin, cp, &low);
        high = low;
        if (end - begin >= 2 && unit(fmt, begin) == '-') {
            ++begin;
            begin += set_unit(fmt, begin, cp, &high);
        }
        if ((low <= ch && ch <= high) || (high <= ch && ch <= low))
            return !invert;
    }
    return invert;
}

/* Return source units consumed. Same-width transfers copy code units.
   Cross-width transfers consume and produce whole scalars. */
static lr_size_t characters(struct input text, lr_size_t start, struct input fmt,
                            lr_size_t begin, lr_size_t end, unsigned code, lr_size_t width,
                            int to_wide, void *out, lr_locale_t locale, bool& encoding_error)
{
    unsigned cp = lr_ctype(locale)->cp;
    lr_size_t consumed = 0, produced = 0;
    while (width) {
        lr_size_t i = start + consumed;
        unsigned ch = unit(text, i);
        if (!ch || (code == 's' && space(ch, text.wide, locale)) ||
            (code == '[' && text.wide == to_wide && !in_set(ch, fmt, begin, end, 0)))
            break;
        if (text.wide == to_wide) {
            if (out) {
                if (to_wide)
                    ((lr_wchar_t *)out)[produced] = (lr_wchar_t)ch;
                else
                    ((char *)out)[produced] = (char)ch;
            }
            ++consumed;
            ++produced;
            --width;
        } else if (to_wide) {
            unsigned scalar;
            unsigned n = lr_decode_scalar(cp, (const char *)text.data + i, 4, &scalar);
            // A malformed sequence is an input failure, even after a
            // valid prefix. Delimiters and width limits are normal stops.
            if (!n) {
                encoding_error = true;
                break;
            }
            if (code == '[' && !in_set(scalar, fmt, begin, end, cp))
                break;
            unsigned units = scalar > 0xffff ? 2 : 1;
            if (width < units)
                break;
            if (out) {
                lr_wchar_t *dst = (lr_wchar_t *)out + produced;
                if (units == 1) {
                    dst[0] = (lr_wchar_t)scalar;
                } else {
                    scalar -= 0x10000;
                    dst[0] = (lr_wchar_t)(0xd800 + (scalar >> 10));
                    dst[1] = (lr_wchar_t)(0xdc00 + (scalar & 1023));
                }
            }
            produced += units;
            consumed += n;
            width -= units;
        } else {
            unsigned units = wide_scalar(text, i, &ch);
            if (!units || width < units)
                break;
            if (code == '[' && !in_set(ch, fmt, begin, end, utf16_set))
                break;
            char bytes[4];
            unsigned n = lr_encode_scalar(cp, ch, bytes);
            if (!n)
                break;
            if (out)
                for (unsigned j = 0; j < n; ++j)
                    ((char *)out)[produced + j] = bytes[j];
            produced += n;
            consumed += units;
            width -= units;
        }
    }
    if (consumed && out && code != 'c') {
        if (to_wide)
            ((lr_wchar_t *)out)[produced] = 0;
        else
            ((char *)out)[produced] = 0;
    }
    return consumed;
}
