# SPDX-License-Identifier: MIT
"""Keep the published Qt recipe entry point compatible."""
from package import main

if __name__ == "__main__":
    main(legacy=True)
