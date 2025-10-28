# Serene 

A simple Rust-based x86_64 UEFI kernel

#### The git history of the project was lost :( because now its rust 

## Adapted from the Limine template for Rust

### Dependencies

Building this project requires Rust (via `rustup` and Cargo), GNU make (`gmake`), and a Clang/LLVM toolchain for cross-compilation. Use `make` on GNU/Linux or `gmake` on other systems.

For ISO generation with `make all`, install `xorriso`. For HDD/USB images with `make all-hdd`, install `sgdisk` (from `gdisk` or `gptfdisk`) and `mtools`.

### Toolchain Selection

Set the `TOOLCHAIN` variable to `llvm` for Clang/LLVM. Use `TOOLCHAIN_PREFIX` for custom prefixes, e.g., `x86_64-elf-`.

Example:
```
make TOOLCHAIN=llvm
```
or:
```
make TOOLCHAIN_PREFIX=x86_64-elf-
```

### Architectural Targets

##### Note: aarch64 support is minimal and outdated
The `ARCH` make variable sets the target architecture. Default is `x86_64`. Other options: `aarch64`.

### Makefile Targets

`make all` compiles the Rust kernel (from `kernel/`) and creates a bootable ISO.

`make all-hdd` compiles the kernel and generates a raw image for USB or HDD.

`make run` builds the ISO and runs it in QEMU (if installed).

`make run-hdd` builds the HDD image and runs it in QEMU (if installed).
