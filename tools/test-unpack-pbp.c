/* Host-side regression test for unpack-pbp input validation. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static const char *outputs[] = {
    "PARAM.SFO", "ICON0.PNG", "ICON1.PMF", "PIC0.PNG",
    "PIC1.PNG", "SND0.AT3", "DATA.PSP", "DATA.PSAR"
};

static int write_file(const char *path, const void *data, size_t size)
{
    FILE *file = fopen(path, "wb");
    if (!file)
        return 0;
    int ok = fwrite(data, 1, size, file) == size;
    return fclose(file) == 0 && ok;
}

static int matches(const char *path, const char *expected)
{
    char buffer[16];
    FILE *file = fopen(path, "rb");
    if (!file)
        return 0;
    size_t size = fread(buffer, 1, sizeof(buffer), file);
    int ok = !ferror(file) && size == strlen(expected) &&
             memcmp(buffer, expected, size) == 0;
    fclose(file);
    return ok;
}

static int run_case(const char *name, const uint32_t offsets[8],
                    size_t size, int valid)
{
    unsigned char pbp[44] = {0, 'P', 'B', 'P', 0, 0, 1, 0};
    for (size_t i = 0; i < 8; ++i)
        for (size_t byte = 0; byte < 4; ++byte)
            pbp[8 + 4 * i + byte] = (unsigned char)(offsets[i] >> (8 * byte));
    memcpy(pbp + 40, "ABCD", 4);

    for (size_t i = 0; i < 8; ++i)
        unlink(outputs[i]);
    if (!write_file("input.pbp", pbp, size) ||
        (!valid && !write_file(outputs[0], "keep", 4)))
        return 0;

    int status = system("../unpack-pbp input.pbp");
    int ok = status != -1 && WIFEXITED(status);
    if (valid) {
        ok = ok && WEXITSTATUS(status) == 0 && matches(outputs[0], "ABC") &&
             matches(outputs[7], "D");
    } else {
        ok = ok && WEXITSTATUS(status) != 0 && matches(outputs[0], "keep");
    }
    for (size_t i = 1; i < (valid ? 7 : 8); ++i)
        ok = ok && access(outputs[i], F_OK) != 0;

    printf("%s: %s\n", name, ok ? "PASS" : "FAIL");
    return ok;
}

int main(void)
{
    const uint32_t valid[] = {40, 43, 43, 43, 43, 43, 43, 43};
    const uint32_t in_header[] = {39, 43, 43, 43, 43, 43, 43, 43};
    const uint32_t descending[] = {40, 43, 42, 43, 43, 43, 43, 43};
    const uint32_t past_eof[] = {40, 43, 43, 43, 43, 43, 43, 45};
    char directory[] = "unpack-pbp-test.XXXXXX";

    if (!mkdtemp(directory))
        return EXIT_FAILURE;
    if (chdir(directory) != 0) {
        rmdir(directory);
        return EXIT_FAILURE;
    }

    int ok = run_case("Valid PBP with empty sections", valid, 44, 1);
    ok &= run_case("Truncated header", valid, 39, 0);
    ok &= run_case("Offset inside header", in_header, 44, 0);
    ok &= run_case("Descending offsets", descending, 44, 0);
    ok &= run_case("Offset beyond EOF", past_eof, 44, 0);

    for (size_t i = 0; i < 8; ++i)
        unlink(outputs[i]);
    unlink("input.pbp");
    if (chdir("..") != 0 || rmdir(directory) != 0)
        return EXIT_FAILURE;
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
