# SPDX-License-Identifier: MIT
"""File and locale tags for the three accepted GNU caller profiles."""


def flags_for(time, offset):
    return ["-DLR_FILE_TIME_BITS=%d" % time, "-DLR_FILE_OFFSET_BITS=%d" % offset]


class ConsumerProfile:
    """The host chooses time_t independently of pointer width. Both use off64."""

    def __init__(self, spec):
        self.target = spec["gnu"]
        self.name = "h5"
        self.folder = "consumer"
        self.time_bits = spec["bits"]
        self.tag = "t%do64" % self.time_bits
        wide = spec.get("h5_wide", False)
        self.lconv_size = 48 if spec["bits"] == 32 else (152 if wide else 88)
        self.flags = flags_for(self.time_bits, 64) + ["-include", "longreach/file_contract.h",
                                                      "-include", "longreach/lconv.h"]
        if self.lconv_size == 152:
            # This existing switch changes only the lconv layout.
            self.flags.append("-DLR_P3_LCONV")

    @property
    def directives(self):
        return ["/FAILIFMISMATCH:LongreachFileABI=" + self.tag,
                "/FAILIFMISMATCH:LongreachLconvABI=" + str(self.lconv_size)]

    def check_objects(self, invoke, out, objects):
        trace = invoke(out, "llvm-readobj", "--coff-directives", *objects)
        sections = invoke(out, "llvm-readobj", "--sections", *objects)
        for line in sections.splitlines():
            if line.strip().startswith(("Name: .CRT", "Name: .tls", "Name: .ctors", "Name: .dtors")):
                raise ValueError(("implicit initialization or compiler TLS", line.strip()))
        seen = []
        for block in trace.split("File: ")[1:]:
            name = block.splitlines()[0]
            tags = [s.partition(":")[2].split() for s in block.splitlines()
                    if s.startswith("Directive(s):")]
            if tags != [self.directives]:
                raise ValueError(("consumer ABI directives", name, tags, self.directives))
            seen.append(name)
        if not seen or seen != list(objects):
            raise ValueError(("consumer ABI inputs", seen, list(objects)))

    def check(self, record):
        if (record["target"], record["file_abi"], record.get("consumer_profile"),
                record.get("lconv_size")) != (self.target, self.tag, self.name, self.lconv_size):
            raise ValueError(("rebuild for the consumer ABI", self.target, self.name,
                              self.tag, self.lconv_size))
