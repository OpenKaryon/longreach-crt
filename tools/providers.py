# SPDX-License-Identifier: MIT
"""LLD map contracts for installed-kit probes and optional external clients."""


def owner(rows, name):
    matches = [row[-1] for row in rows if len(row) >= 4 and row[1] == name]
    if len(matches) != 1:
        raise ValueError(("ambiguous or missing map entry", name, matches))
    return matches[0]


def routes(prefix, extended):
    iat = "__imp_" + prefix
    return {
        "stdio_lines": {
            prefix + "getc": "longreach-stdio-iat:stdio_char.obj",
            prefix + "putc": "longreach-stdio-iat:stdio_char.obj",
            prefix + "fread": "longreach-stdio-iat:stdio_iat.obj",
            prefix + "fwrite": "longreach-stdio-iat:stdio_iat.obj",
        },
        "native_locale": {
            iat + "wcrtomb_s": "longreach-compat-iat:h5_wcrtomb.obj",
            iat + "localeconv": ("longreach-consumer:h5_lconv.obj" if extended
                                  else "os-msvcrt:msvcrt.dll"),
        },
        "wide_ctype": {
            iat + "_iswctype_l": "longreach-locale-iat:locale_iat.obj",
        },
    }


def check_routes(rows, expected, prefix):
    # Also check the functions reached through the LR import slots.
    functions = {"wcrtomb_s": "wcrtomb.obj", "_iswctype_l": "ctype.obj"}
    checks = dict(expected)
    for name, member in functions.items():
        if "__imp_" + prefix + name in expected:
            checks[prefix + name] = "longreach-consumer:" + member
    for name in ("fread", "fwrite"):
        direct = prefix + name
        if direct in expected:
            checks["__imp_" + direct] = expected[direct]
    locale = "__imp_" + prefix + "localeconv"
    if expected.get(locale) == "longreach-consumer:h5_lconv.obj":
        checks[prefix + "localeconv"] = expected[locale]
    for name, provider in checks.items():
        actual = owner(rows, name)
        if actual != provider:
            raise ValueError(("unexpected provider", name, actual, provider))
