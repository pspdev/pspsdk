/* Host-side regression test for PARAM.SFO generation and PBP integration. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

struct expected {
    const char *name;
    const char *string;
    uint32_t number;
};

#define S(key, value) { key, value, 0 }
#define D(key, value) { key, NULL, value }
#define COUNT(array) (sizeof(array) / sizeof((array)[0]))

#define DEFAULTS \
    D("BOOTABLE", 1), S("CATEGORY", "MG"), S("DISC_ID", "UCJS10041"), \
    S("DISC_VERSION", "1.00"), D("PARENTAL_LEVEL", 1), \
    S("PSP_SYSTEM_VER", "1.00"), D("REGION", 0x8000)

static const struct expected standalone[] = {
    DEFAULTS, S("TITLE", "Default title")
};
static const struct expected cmake_default[] = {
    DEFAULTS, S("TITLE", "Default title"), D("MEMSIZE", 2), S("APP_VER", "")
};
static const struct expected cmake_legacy[] = {
    DEFAULTS, S("TITLE", "Legacy title"), D("MEMSIZE", 1), S("APP_VER", "01.30")
};
static const struct expected custom[] = {
    D("ATTRIBUTE", UINT32_MAX), D("BOOTABLE", 0), S("CATEGORY", "EG"),
    S("DISC_ID", "TEST12345"), D("DISC_NUMBER", 1), D("DISC_TOTAL", 2),
    S("DISC_VERSION", "2.50"), S("DRIVER_PATH", "ms0:/Test Driver.prx"),
    D("HRKGMP_VER", 0), D("PARENTAL_LEVEL", 0), S("PBOOT_TITLE", "Patch title"),
    S("PSP_SYSTEM_VER", "6.60"), D("REGION", 0x1234), S("UPDATER_VER", "6.61"),
    D("USE_USB", 0), D("MEMSIZE", 0), D("EFAWARE", 0), S("APP_VER", "01.23"),
    S("TITLE", "-Default title"), S("TITLE_0", "日本語 タイトル"),
    S("TITLE_1", "English title"), S("TITLE_2", "Titre français"),
    S("TITLE_3", "Título español; PSP"), S("TITLE_4", "Deutscher Titel"),
    S("TITLE_5", "Titolo italiano"), S("TITLE_6", "Nederlandse titel"),
    S("TITLE_7", "Título português"), S("TITLE_8", "Русский текст"),
    S("TITLE_9", "한국어 제목"), S("TITLE_10", "繁體中文"), S("TITLE_11", "简体中文")
};
static const struct expected pboot[] = {
    DEFAULTS, S("TITLE", "PBOOT default"), D("MEMSIZE", 2), S("APP_VER", ""),
    S("PBOOT_TITLE", "PBOOT default")
};
static const struct expected pboot_custom[] = {
    DEFAULTS, S("TITLE", "PBOOT default"), D("MEMSIZE", 2), S("APP_VER", ""),
    S("PBOOT_TITLE", "Override title")
};
static const struct expected external[] = {
    DEFAULTS, S("TITLE", "External SFO"), D("CUSTOM", 42)
};

static uint32_t read_le(const unsigned char *p, size_t width)
{
    uint32_t value = 0;
    for (size_t i = 0; i < width; ++i)
        value |= (uint32_t)p[i] << (8 * i);
    return value;
}

/* Parse the serialized entries independently of mksfoex's structs. */
static int check_sfo(const char *path, const struct expected *expected,
                     size_t count, int pbp)
{
    unsigned char buffer[32768], seen[256] = {0};
    FILE *file = fopen(path, "rb");
    size_t size = 0;
    int ok = 0;
    if (!file)
        goto done;
    if (pbp) {
        unsigned char header[40];
        if (fread(header, 1, sizeof(header), file) != sizeof(header) ||
            memcmp(header, "\0PBP", 4))
            goto done;
        uint32_t start = read_le(header + 8, 4), end = read_le(header + 12, 4);
        if (start != sizeof(header) || end < start || end - start > sizeof(buffer))
            goto done;
        size = fread(buffer, 1, end - start, file);
        if (size != end - start)
            goto done;
    } else {
        size = fread(buffer, 1, sizeof(buffer), file);
        if (ferror(file) || !feof(file))
            goto done;
    }

    if (size < 20 || memcmp(buffer, "\0PSF", 4) || read_le(buffer + 4, 4) != 0x101 ||
        read_le(buffer + 16, 4) != count || count > COUNT(seen))
        goto done;
    size_t keys = read_le(buffer + 8, 4), data = read_le(buffer + 12, 4);
    if (keys != 20 + count * 16 || data < keys || data > size || data % 4)
        goto done;

    size_t next_key = 0, next_data = 0;
    for (size_t i = 0; i < count; ++i) {
        const unsigned char *entry = buffer + 20 + 16 * i;
        size_t key = read_le(entry, 2), len = read_le(entry + 4, 4);
        size_t total = read_le(entry + 8, 4), offset = read_le(entry + 12, 4);
        if (key != next_key || key >= data - keys || entry[2] != 4 ||
            offset != next_data || offset > size - data ||
            !len || len > total || total % 4 || total > size - data - offset)
            goto done;
        const char *name = (const char *)buffer + keys + key;
        const char *end = memchr(name, 0, data - keys - key);
        if (!end)
            goto done;
        next_key += end - name + 1;
        const unsigned char *value = buffer + data + offset;
        size_t j;
        for (j = 0; j < count; ++j)
            if (!strcmp(expected[j].name, name))
                break;
        if (j == count || seen[j]++)
            goto done;
        if (expected[j].string) {
            if (entry[3] != 2 || len != strlen(expected[j].string) + 1 ||
                total != (len + 3) / 4 * 4 || memcmp(value, expected[j].string, len))
                goto done;
        } else if (entry[3] != 4 || len != 4 || total != 4 ||
                   read_le(value, 4) != expected[j].number) {
            goto done;
        }
        for (size_t k = len; k < total; ++k)
            if (value[k] != 0)
                goto done;
        next_data += total;
    }
    if (next_data != size - data)
        goto done;
    for (size_t i = keys + next_key; i < data; ++i)
        if (buffer[i] != 0)
            goto done;
    ok = 1;
done:
    if (file)
        fclose(file);
    printf("%s: %s\n", path, ok ? "PASS" : "FAIL");
    return ok;
}

static int run(const char *command, int valid)
{
    int status = system(command);
    int ok = status != -1 && WIFEXITED(status) &&
             (WEXITSTATUS(status) == 0) == valid;
    if (!ok)
        fprintf(stderr, "Unexpected exit status: %s\n", command);
    return ok;
}

static int invalid(const char *options)
{
    char command[512];
    unlink("invalid.sfo");
    snprintf(command, sizeof(command), "../mksfoex %s Title invalid.sfo", options);
    return run(command, 0) && access("invalid.sfo", F_OK) != 0;
}

static int test_capacity(void)
{
    /* The 256-entry boundary includes eight automatically generated entries. */
    enum { max_entries = 256, custom_count = max_entries - COUNT(standalone) };
    struct expected expected[max_entries];
    char keys[custom_count][16], command[8192] = "../mksfoex";
    size_t pos = strlen(command);
    memcpy(expected, standalone, sizeof(standalone));
    for (size_t i = 0; i < custom_count; ++i) {
        snprintf(keys[i], sizeof(keys[i]), "CUSTOM_%u", (unsigned)i);
        expected[COUNT(standalone) + i] = (struct expected)D(keys[i], (uint32_t)i);
        int len = snprintf(command + pos, sizeof(command) - pos,
                           " -d %s=%u", keys[i], (unsigned)i);
        if (len < 0 || (size_t)len >= sizeof(command) - pos)
            return 0;
        pos += len;
    }
    snprintf(command + pos, sizeof(command) - pos, " 'Default title' capacity.sfo");
    int ok = run(command, 1);
    ok &= check_sfo("capacity.sfo", expected, COUNT(expected), 0);
    unlink("capacity.sfo");
    snprintf(command + pos, sizeof(command) - pos, " -d EXTRA=1 'Default title' invalid.sfo");
    ok &= run(command, 0) && access("invalid.sfo", F_OK) != 0;

    char large[8193], large_command[sizeof(large) + 128];
    memset(large, 'x', sizeof(large) - 1);
    large[sizeof(large) - 1] = 0;
    snprintf(large_command, sizeof(large_command), "../mksfoex -s CUSTOM=%s Title invalid.sfo", large);
    ok &= run(large_command, 0) && access("invalid.sfo", F_OK) != 0;
    snprintf(large_command, sizeof(large_command), "../mksfoex -d %s=1 Title invalid.sfo", large);
    ok &= run(large_command, 0) && access("invalid.sfo", F_OK) != 0;
    return ok;
}

static int test_legacy_mksfo(void)
{
    /* mksfo's fixed template is intentionally unchanged. */
    unsigned char buffer[512];
    int ok = run("../mksfo 'Legacy title' legacy.sfo", 1);
    FILE *file = fopen("legacy.sfo", "rb");
    if (!file)
        return 0;
    size_t size = fread(buffer, 1, sizeof(buffer), file);
    ok &= size >= 0x118 + sizeof("Legacy title") &&
          !memcmp(buffer, "\0PSF", 4) &&
          !memcmp(buffer + 0x118, "Legacy title", sizeof("Legacy title"));
    fclose(file);
    unlink("legacy.sfo");
    printf("mksfo legacy template: %s\n", ok ? "PASS" : "FAIL");
    return ok;
}

static int test_standalone(void)
{
    char directory[] = "mksfoex-test.XXXXXX";
    if (!mkdtemp(directory) || chdir(directory))
        return 0;
    int ok = run("../mksfoex 'Default title' default.sfo", 1);
    ok &= check_sfo("default.sfo", standalone, COUNT(standalone), 0);
    ok &= run("../mksfoex -d ATTRIBUTE=0xffffffff -d BOOTABLE=0 -s CATEGORY=EG "
              "-s DISC_ID=TEST12345 -d DISC_NUMBER=1 -d DISC_TOTAL=2 "
              "-s DISC_VERSION=2.50 -s 'DRIVER_PATH=ms0:/Test Driver.prx' "
              "-d HRKGMP_VER=0 -d PARENTAL_LEVEL=0 -s 'PBOOT_TITLE=Patch title' "
              "-s PSP_SYSTEM_VER=6.60 -d REGION=0x1234 -s UPDATER_VER=6.61 "
              "-d USE_USB=0 -d MEMSIZE=0 -d EFAWARE=0 -s APP_VER=01.23 "
              "-s 'TITLE_0=日本語 タイトル' -s 'TITLE_1=English title' "
              "-s 'TITLE_2=Titre français' -s 'TITLE_3=Título español; PSP' "
              "-s 'TITLE_4=Deutscher Titel' -s 'TITLE_5=Titolo italiano' "
              "-s 'TITLE_6=Nederlandse titel' -s 'TITLE_7=Título português' "
              "-s 'TITLE_8=Русский текст' -s 'TITLE_9=한국어 제목' "
              "-s 'TITLE_10=繁體中文' -s 'TITLE_11=简体中文' "
              "-- '-Default title' custom.sfo", 1);
    ok &= check_sfo("custom.sfo", custom, COUNT(custom), 0);
    ok &= run("../mksfoex -p -d MEMSIZE=2 -s APP_VER= 'PBOOT default' pboot.sfo", 1);
    ok &= check_sfo("pboot.sfo", pboot, COUNT(pboot), 0);
    ok &= run("../mksfoex -p -d MEMSIZE=2 -s APP_VER= -s 'PBOOT_TITLE=Override title' "
              "'PBOOT default' pboot.sfo", 1);
    ok &= check_sfo("pboot.sfo", pboot_custom, COUNT(pboot_custom), 0);
    ok &= invalid("-d ATTRIBUTE=invalid");
    ok &= invalid("-d ATTRIBUTE=4294967296");
    ok &= invalid("-d ATTRIBUTE=-1");
    ok &= invalid("-d ATTRIBUTE=");
    ok &= invalid("-d ATTRIBUTE=1junk");
    ok &= invalid("-s CATEGORY");
    ok &= invalid("-d =1");
    ok &= invalid("-s CATEGORY=TOOLONG");
    ok &= invalid("-d CATEGORY=1");
    ok &= invalid("-s BOOTABLE=1");
    ok &= invalid("-s CATEGORY=MG -s CATEGORY=EG");
    ok &= invalid("-s 'TITLE_3=\xc0\xaf'");
    ok &= invalid("--unknown");
    ok &= run("../mksfoex Title missing-dir/output.sfo", 0);

    char title[129], command[256];
    memset(title, 'x', sizeof(title) - 1);
    title[127] = 0;
    snprintf(command, sizeof(command), "../mksfoex -s TITLE_3=%s Title boundary.sfo", title);
    const struct expected boundary[] = { DEFAULTS, S("TITLE", "Title"), S("TITLE_3", title) };
    ok &= run(command, 1);
    ok &= check_sfo("boundary.sfo", boundary, COUNT(boundary), 0);
    title[127] = 'x';
    title[128] = 0;
    snprintf(command, sizeof(command), "-s TITLE_3=%s", title);
    ok &= invalid(command);

    memset(title, 'x', 125);
    memcpy(title + 125, "\xc3\xa9", 3);
    snprintf(command, sizeof(command), "../mksfoex -s TITLE_3=%s Title boundary.sfo", title);
    ok &= run(command, 1);
    ok &= check_sfo("boundary.sfo", boundary, COUNT(boundary), 0);
    memset(title, 'x', 126);
    memcpy(title + 126, "\xc3\xa9", 3);
    snprintf(command, sizeof(command), "-s TITLE_3=%s", title);
    ok &= invalid(command);
    ok &= test_capacity();
    ok &= test_legacy_mksfo();

    unlink("default.sfo");
    unlink("custom.sfo");
    unlink("pboot.sfo");
    unlink("boundary.sfo");
    unlink("invalid.sfo");
    return chdir("..") == 0 && rmdir(directory) == 0 && ok;
}

static int check_pbp(const char *dir, const char *file,
                     const struct expected *expected, size_t count)
{
    char path[4096];
    int len = snprintf(path, sizeof(path), "%s/%s", dir, file);
    return len >= 0 && (size_t)len < sizeof(path) && check_sfo(path, expected, count, 1);
}

int main(int argc, char **argv)
{
    if (argc == 1)
        return test_standalone() ? EXIT_SUCCESS : EXIT_FAILURE;
    if (argc != 3 || strcmp(argv[1], "--pbp")) {
        fprintf(stderr, "Usage: %s [--pbp fixture-build-dir]\n", argv[0]);
        return EXIT_FAILURE;
    }
    int ok = check_pbp(argv[2], "default/EBOOT.PBP", cmake_default, COUNT(cmake_default));
    ok &= check_pbp(argv[2], "legacy/EBOOT.PBP", cmake_legacy, COUNT(cmake_legacy));
    ok &= check_pbp(argv[2], "custom space/EBOOT.PBP", custom, COUNT(custom));
    ok &= check_pbp(argv[2], "pboot/PBOOT.PBP", pboot, COUNT(pboot));
    ok &= check_pbp(argv[2], "pboot-custom/PBOOT.PBP", pboot_custom, COUNT(pboot_custom));
    ok &= check_pbp(argv[2], "external/EBOOT.PBP", external, COUNT(external));
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
