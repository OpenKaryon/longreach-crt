// SPDX-License-Identifier: MIT
#include "locale_private.h"

extern "C" __declspec(dllimport) unsigned __stdcall GetACP(void);
extern "C" __declspec(dllimport) unsigned long __stdcall GetUserDefaultLCID(void);

struct language {
    const char *tag, *legacy, *page;
    unsigned long id;
    unsigned acp;
};

static constexpr language supported[] = {
    {"en-US", "English_United States", "1252", 0x0409, 1252},
    {"ru-RU", "Russian_Russia", "1251", 0x0419, 1251},
    {"ja-JP", "Japanese_Japan", "932", 0x0411, 932}
};

static unsigned fold(unsigned ch)
{
    return ch >= 'A' && ch <= 'Z' ? ch + 32 : ch;
}

static int matches(const char *begin, const char *end, const char *name)
{
    while (begin != end && *name && fold((unsigned char)*begin) == fold((unsigned char)*name)) {
        ++begin;
        ++name;
    }
    return begin == end && !*name;
}

/* Return the canonical index. The user's LCID chooses the language for
   code-page-only forms. An empty name also asks for the active system ACP. */
static unsigned region_index(const char *begin, const char *end)
{
    if (end - begin == 1 && *begin == 'C')
        return 0;
    const char *dot = begin;
    while (dot != end && *dot != '.')
        ++dot;
    unsigned long id = begin == dot ? GetUserDefaultLCID() : 0;
    for (unsigned i = 0; i < sizeof(supported) / sizeof(*supported); ++i) {
        const struct language *lang = &supported[i];
        if (begin == dot ? id != lang->id :
                !matches(begin, dot, lang->tag) && !matches(begin, dot, lang->legacy))
            continue;
        unsigned cp = lang->acp;
        if (begin == end)
            cp = GetACP();
        else if (dot != end) {
            const char *page = dot + 1;
            if (matches(page, end, "UTF-8") || matches(page, end, "UTF8") ||
                matches(page, end, "65001"))
                cp = 65001;
            else if (!matches(page, end, "ACP") && !matches(page, end, lang->page))
                return LR_REGION_COUNT;
        }
        for (unsigned j = 1; j < LR_REGION_COUNT; ++j)
            if (lr_regions[j].lcid == lang->id && lr_regions[j].cp == cp)
                return j;
        break;
    }
    return LR_REGION_COUNT;
}

int lr_parse_locale(int category, const char *name, unsigned *key)
{
    if (!name || (unsigned)category > LR_LC_TIME)
        return 0;
    const char *end = name;
    while (end - name < LR_LOCALE_INPUT && *end)
        ++end;
    if (end - name == LR_LOCALE_INPUT)
        return 0;
    int mixed = category == LR_LC_ALL && name[0] == 'L' && name[1] == 'C';
    unsigned single = mixed ? 0 : region_index(name, end);
    if (single == LR_REGION_COUNT)
        return 0;
    unsigned result = 0;
    for (int c = LR_LC_COLLATE; c <= LR_LC_TIME; ++c) {
        if (category && category != c)
            continue;
        unsigned index = single;
        if (mixed) {
            for (const char *label = lr_category_labels[c]; *label; ++label)
                if (name == end || *name++ != *label)
                    return 0;
            const char *start = name;
            while (name != end && *name != ';')
                ++name;
            if (start == name || (name == end) != (c == LR_LC_TIME))
                return 0;
            index = region_index(start, name);
            if (index == LR_REGION_COUNT)
                return 0;
            if (name != end)
                ++name;
        }
        result |= lr_code(index, c);
    }
    *key = result;
    return 1;
}
