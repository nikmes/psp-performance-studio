# PSP Target Backend

Device-specific code for the PSP belongs here:

- the PSPProfiler target agent;
- PSPLink Next / USBHostFS extensions;
- PSP-specific collection, transport and capability handling.

Nothing in this directory belongs in `core/`. The core must stay device-agnostic so a second target can reuse it.
