/* Host-side regression test for PRX section-name validation. */
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "elftypes.h"
#include "prxtypes.h"

enum { SEC_NULL, SEC_MODULE, SEC_RELOC, SEC_EXTRA, SEC_NAMES, SEC_COUNT };

struct Fixture {
    Elf32_Ehdr header;
    Elf32_Shdr sections[SEC_COUNT];
    struct PspModuleInfo module;
    Elf32_Rel reloc;
    char names[256];
};

static struct Fixture fixture(size_t length)
{
    struct Fixture elf = {0};
    static const char names[] = "\0" PSP_MODULE_INFO_NAME "\0.rel.module\0.shstrtab";
    elf.header.e_magic = LW(ELF_MAGIC);
    elf.header.e_class = 1;
    elf.header.e_data = 1;
    elf.header.e_idver = 1;
    elf.header.e_type = LH(ELF_EXEC_TYPE);
    elf.header.e_machine = LH(ELF_MACHINE_MIPS);
    elf.header.e_version = LW(1);
    elf.header.e_ehsize = LH(sizeof(Elf32_Ehdr));
    elf.header.e_shoff = LW(offsetof(struct Fixture, sections));
    elf.header.e_shentsize = LH(sizeof(Elf32_Shdr));
    elf.header.e_shnum = LH(SEC_COUNT);
    elf.header.e_shstrndx = LH(SEC_NAMES);
    memcpy(elf.names, names, sizeof(names));
    memset(elf.names + sizeof(names), 'a', length);

    elf.sections[SEC_MODULE] = (Elf32_Shdr) {
        .sh_name = LW(1), .sh_type = LW(SHT_PROGBITS),
        .sh_flags = LW(SHF_ALLOC), .sh_offset = LW(offsetof(struct Fixture, module)),
        .sh_size = LW(sizeof(elf.module)), .sh_addralign = LW(4)
    };
    elf.sections[SEC_RELOC] = (Elf32_Shdr) {
        .sh_name = LW(1 + sizeof(PSP_MODULE_INFO_NAME)), .sh_type = LW(SHT_PRXRELOC),
        .sh_info = LW(SEC_MODULE), .sh_offset = LW(offsetof(struct Fixture, reloc)),
        .sh_size = LW(sizeof(elf.reloc)), .sh_entsize = LW(sizeof(elf.reloc))
    };
    elf.sections[SEC_EXTRA] = (Elf32_Shdr) {
        .sh_name = LW(sizeof(names)), .sh_type = LW(SHT_PROGBITS)
    };
    elf.sections[SEC_NAMES] = (Elf32_Shdr) {
        .sh_name = LW(1 + sizeof(PSP_MODULE_INFO_NAME) + sizeof(".rel.module")),
        .sh_type = LW(SHT_STRTAB), .sh_offset = LW(offsetof(struct Fixture, names)),
        .sh_size = LW(sizeof(names) + length + 1), .sh_addralign = LW(1)
    };
    return elf;
}

static int run_case(const char *name, const struct Fixture *elf, int valid)
{
    unlink("output.prx");
    FILE *file = fopen("input.elf", "wb");
    if (!file)
        return 0;
    int ok = fwrite(elf, sizeof(*elf), 1, file) == 1;
    if (fclose(file) != 0 || !ok)
        return 0;

    int status = system("../psp-prxgen input.elf output.prx");
    ok = status != -1 && WIFEXITED(status) &&
         WEXITSTATUS(status) == (valid ? EXIT_SUCCESS : EXIT_FAILURE) &&
         ((access("output.prx", F_OK) == 0) == valid);
    printf("%s: %s\n", name, ok ? "PASS" : "FAIL");
    return ok;
}

int main(void)
{
    char directory[] = "psp-prxgen-test.XXXXXX";
    if (!mkdtemp(directory))
        return EXIT_FAILURE;
    if (chdir(directory) != 0) {
        rmdir(directory);
        return EXIT_FAILURE;
    }

    struct Fixture elf = fixture(ELF_SECT_MAX_NAME - 1);
    int ok = run_case("Maximum supported name length", &elf, 1);
    elf = fixture(ELF_SECT_MAX_NAME);
    ok &= run_case("Name exceeds capacity", &elf, 0);
    elf = fixture(4);
    elf.sections[SEC_NAMES].sh_size = LW(LW(elf.sections[SEC_NAMES].sh_size) - 1);
    ok &= run_case("Unterminated name", &elf, 0);
    elf = fixture(4);
    elf.sections[SEC_EXTRA].sh_name = elf.sections[SEC_NAMES].sh_size;
    ok &= run_case("Name offset at end of table", &elf, 0);
    elf = fixture(4);
    elf.header.e_shstrndx = LH(SEC_COUNT);
    ok &= run_case("Invalid string table index", &elf, 0);
    elf = fixture(4);
    elf.sections[SEC_NAMES].sh_size = LW(sizeof(elf.names) + 1);
    ok &= run_case("String table beyond EOF", &elf, 0);
    elf = fixture(4);
    elf.header.e_shoff = LW(sizeof(elf));
    ok &= run_case("Section headers beyond EOF", &elf, 0);

    unlink("input.elf");
    unlink("output.prx");
    if (chdir("..") != 0 || rmdir(directory) != 0)
        return EXIT_FAILURE;
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
