// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#include "elf.h"
#include "arch/limine_requests.h"
#include <stdint.h>
#include "elf.h"
#include "clib/string.h"

const char* resolve_symbol(uint64_t addr) {
    uint64_t elf_base = (uint64_t)get_kernel_executable()->executable_file->address;
    elf64_elf_header_t* ehdr = (elf64_elf_header_t*)elf_base;

    if (ehdr->e_ident[0] != 0x7f ||
        ehdr->e_ident[1] != 'E'  ||
        ehdr->e_ident[2] != 'L'  ||
        ehdr->e_ident[3] != 'F')
        return "invalid ELF";

    elf64_section_header_t* shdrs = (elf64_section_header_t*)(elf_base + ehdr->e_shoff);
    elf64_section_header_t* sh_strtab = &shdrs[ehdr->e_shstrndx];
    const char* sh_strtab_p = (const char*)(elf_base + sh_strtab->sh_offset);

    elf64_section_header_t* symtab_hdr = NULL;
    elf64_section_header_t* strtab_hdr = NULL;

    for (uint16_t i = 0; i < ehdr->e_shnum; i++) {
        const char* name = sh_strtab_p + shdrs[i].sh_name;
        if (strcmp(name, ".symtab") == 0) {
            symtab_hdr = &shdrs[i];
        } else if (strcmp(name, ".strtab") == 0) {
            strtab_hdr = &shdrs[i];
        }
    }

    if (!symtab_hdr || !strtab_hdr)
        return "no symbols";

    elf64_symbol_t* symtab = (elf64_symbol_t*)(elf_base + symtab_hdr->sh_offset);
    size_t sym_count = symtab_hdr->sh_size / sizeof(elf64_symbol_t);
    const char* strtab = (const char*)(elf_base + strtab_hdr->sh_offset);

    const char* closest = "unknown";
    uint64_t closest_diff = (uint64_t)-1;

    for (size_t i = 0; i < sym_count; i++) {
        elf64_symbol_t* sym = &symtab[i];
        if ((sym->st_info & 0x0f) != ELF_SYMBOL_TYPE_FUNCTION)
            continue;

        if (addr >= sym->st_value && addr < sym->st_value + sym->st_size)
            return strtab + sym->st_name;

        if (addr > sym->st_value && addr - sym->st_value < closest_diff) {
            closest_diff = addr - sym->st_value;
            closest = strtab + sym->st_name;
        }
    }

    return closest;
}