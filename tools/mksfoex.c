/*
# _____     ___ ____     ___ ____
#  ____|   |    ____|   |        | |____|    https://github.com/pspdev
# |     ___|   |     ___|    ____| |    \    PSPDEV Open Source Project.
#-----------------------------------------------------------------------
# Review pspsdk README & LICENSE files for further details.
#
# New and improved mksfo
#
*/
#include <stdio.h>
#include <stdint.h>
#include <getopt.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <ctype.h>

#define PSF_MAGIC    0x46535000
#define PSF_VERSION  0x00000101

struct SfoHeader 
{
	uint32_t magic;
	uint32_t version;
	uint32_t keyofs;
	uint32_t valofs;
	uint32_t count;
} __attribute__((packed));

struct SfoEntry
{
	uint16_t nameofs;
	uint8_t  alignment;
	uint8_t  type;
	uint32_t valsize;
	uint32_t totalsize;
	uint32_t dataofs;
} __attribute__((packed));

#define PSF_TYPE_BIN  0
#define PSF_TYPE_STR  2
#define PSF_TYPE_VAL  4

struct EntryContainer
{
	const char *name;
	int type;
	uint32_t value;
	const char *data;
};

struct EntryContainer g_defaults[] = {
	{ "BOOTABLE", PSF_TYPE_VAL, 1, NULL },
	{ "CATEGORY", PSF_TYPE_STR, 0, "MG" },
	{ "DISC_ID",  PSF_TYPE_STR, 0, "UCJS10041" },
	{ "DISC_VERSION", PSF_TYPE_STR, 0, "1.00" },
	{ "PARENTAL_LEVEL", PSF_TYPE_VAL, 1, NULL },
	{ "PSP_SYSTEM_VER", PSF_TYPE_STR, 0, "1.00" },
	{ "REGION", PSF_TYPE_VAL, 0x8000, NULL },
};

#define MAX_OPTIONS (256)

/* PSP PBP string limits include the terminating NUL. See:
 * https://www.psdevwiki.com/ps3/PBP#PARAM.SFO
 * Keep the existing compact, four-byte-aligned allocation for each value.
 */
static size_t string_limit(const char *name)
{
	static const struct {
		const char *name;
		size_t limit;
	} fields[] = {
		{ "CATEGORY", 4 },
		{ "DISC_ID", 16 },
		{ "DISC_VERSION", 8 },
		{ "DRIVER_PATH", 64 },
		{ "PBOOT_TITLE", 128 },
		{ "PSP_SYSTEM_VER", 8 },
		{ "TITLE", 128 },
		{ "UPDATER_VER", 8 },
	};
	size_t i;

	for (i = 0; i < sizeof(fields) / sizeof(fields[0]); ++i)
		if (!strcmp(name, fields[i].name))
			return fields[i].limit;

	if (!strncmp(name, "TITLE_", 6) && isdigit((unsigned char)name[6]) &&
	    (name[7] == '\0' ||
	     (isdigit((unsigned char)name[7]) && name[8] == '\0')))
		return 128;
	return 0;
}

static int is_dword_field(const char *name)
{
	static const char *fields[] = {
		"ATTRIBUTE", "BOOTABLE", "DISC_NUMBER", "DISC_TOTAL",
		"HRKGMP_VER", "PARENTAL_LEVEL", "REGION", "USE_USB",
		"MEMSIZE", "EFAWARE"
	};
	size_t i;
	for (i = 0; i < sizeof(fields) / sizeof(fields[0]); ++i)
		if (!strcmp(name, fields[i]))
			return 1;
	return 0;
}

static int valid_utf8(const unsigned char *str)
{
	while (*str) {
		unsigned char first = *str++;
		unsigned char min = 0x80, max = 0xbf;
		int remaining;

		if (first < 0x80)
			continue;
		if (first >= 0xc2 && first <= 0xdf)
			remaining = 1;
		else if (first >= 0xe0 && first <= 0xef) {
			remaining = 2;
			if (first == 0xe0) min = 0xa0;
			if (first == 0xed) max = 0x9f;
		} else if (first >= 0xf0 && first <= 0xf4) {
			remaining = 3;
			if (first == 0xf0) min = 0x90;
			if (first == 0xf4) max = 0x8f;
		} else
			return 0;

		while (remaining--) {
			if (*str < min || *str > max)
				return 0;
			++str;
			min = 0x80;
			max = 0xbf;
		}
	}
	return 1;
}

/* Encode explicitly: the on-disk fields have different widths and may be
 * unaligned on the host. */
static void put_le(void *ptr, uint32_t value, size_t width)
{
	unsigned char *bytes = ptr;
	size_t i;
	for (i = 0; i < width; ++i)
		bytes[i] = (unsigned char)(value >> (8 * i));
}

static const char *g_title = NULL;
static const char *g_filename = NULL;
static int g_empty = 0;
static struct EntryContainer g_vals[MAX_OPTIONS];
static int g_pboot_set = 0;

static struct option arg_opts[] = 
{
	{"dword", required_argument, NULL, 'd'},
	{"string", required_argument, NULL, 's'},
	{"empty", no_argument, NULL, 'e'},
	{"pboot", no_argument, NULL, 'p'},
	{ NULL, 0, NULL, 0 }
};

struct EntryContainer *find_free()
{
	int i;

	for(i = 0; i < MAX_OPTIONS; i++)
	{
		if(g_vals[i].name == NULL)
		{
			return &g_vals[i];
		}
	}

	return NULL;
}

struct EntryContainer *find_name(const char *name)
{
	int i;

	for(i = 0; i < MAX_OPTIONS; i++)
	{
		if((g_vals[i].name != NULL) && (strcmp(g_vals[i].name, name) == 0))
		{
			return &g_vals[i];
		}
	}

	return NULL;
}

static int add_option(char *str, int type)
{
	char *equals = NULL;
	unsigned long long value = 0;
	struct EntryContainer *entry;

	equals = strchr(str, '=');
	if(equals == NULL || equals == str)
	{
		fprintf(stderr, "Invalid option (expected NAME=VALUE)\n");
		return 0;
	}

	*equals++ = 0;

	if (find_name(str)) {
		fprintf(stderr, "Duplicate option: %s\n", str);
		return 0;
	}

	if (type == PSF_TYPE_VAL) {
		char *end;
		errno = 0;
		value = strtoull(equals, &end, 0);
		if (!isdigit((unsigned char)equals[0]) || *end ||
		    errno == ERANGE || value > UINT32_MAX) {
			fprintf(stderr, "Invalid DWORD for %s: %s\n", str, equals);
			return 0;
		}
	}

	entry = find_free();
	if(entry == NULL)
	{
		fprintf(stderr, "Maximum options reached\n");
		return 0;
	}

	memset(entry, 0, sizeof(struct EntryContainer));
	entry->name = str;
	entry->type = type;
	entry->value = (uint32_t)value;
	if (type == PSF_TYPE_STR)
		entry->data = equals;

	return 1;
}

/* Process the arguments */
int process_args(int argc, char **argv)
{
	g_title = NULL;
	g_filename = NULL;
	g_empty = 0;

	int ch = getopt_long(argc, argv, "ped:s:", arg_opts, NULL);
	while(ch != -1)
	{
		switch(ch)
		{
			case 'd' : if(!add_option(optarg, PSF_TYPE_VAL))
					   {
						   return 0;
					   }
				break;
			case 's' : if(!add_option(optarg, PSF_TYPE_STR))
					   {
						   return 0;
					   }
				break;
			case 'e' :
				/* Keep the historical behavior of this legacy option. */
				break;
			case 'p' :
				g_pboot_set = 1;
				break;
			default  : return 0;
		};

		ch = getopt_long(argc, argv, "ped:s:", arg_opts, NULL);
	}

	argc -= optind;
	argv += optind;

	if(argc != (g_empty ? 1 : 2))
	{
		return 0;
	}

	if(!g_empty)
	{
		g_title = argv[0];
		argc--;
		argv++;
	}

	if(argc < 1)
	{
		return 0;
	}

	g_filename = argv[0];

	return 1;
}

int main(int argc, char **argv)
{
	FILE *fp;
	size_t i;
	char head[8192];
	char keys[8192];
	char data[8192];
	struct SfoHeader *h;
	struct SfoEntry  *e;
	char *k;
	char *d;
	unsigned int keyofs;
	unsigned int count;

	if(!process_args(argc, argv)) 
	{
		fprintf(stderr, "Usage: mksfoex [options] TITLE output.sfo\n");
		fprintf(stderr, "Options:\n");
		fprintf(stderr, "-d, --dword  NAME=VALUE - Add a new DWORD value\n");
		fprintf(stderr, "-s, --string NAME=STR   - Add a new string value\n");
		fprintf(stderr, "-p, --pboot             - Produce a PBOOT SFO\n");

		return 1;
	}

	if(!g_empty)
	{
		struct EntryContainer *entry;

		for(i = 0; i < (sizeof(g_defaults) / sizeof(struct EntryContainer)); i++)
		{
			if(!find_name(g_defaults[i].name))
			{
				entry = find_free();
				if(entry == NULL)
				{
					fprintf(stderr, "Maximum options reached\n");
					return 1;
				}
				*entry = g_defaults[i];
			}
		}

		if (g_pboot_set) {
			if(!find_name("PBOOT_TITLE")) {
				entry = find_free();
				if (!entry) {
					fprintf(stderr, "Maximum options reached\n");
					return 1;
				}
				entry->name = "PBOOT_TITLE";
				entry->type = PSF_TYPE_STR;
				entry->value = 0;
				entry->data = g_title;
			}
		}

		if(!find_name("TITLE"))
		{
			entry = find_free();
			if (!entry) {
				fprintf(stderr, "Maximum options reached\n");
				return 1;
			}
			entry->name = "TITLE";
			entry->type = PSF_TYPE_STR;
			entry->value = 0;
			entry->data = g_title;
		}
	}

	memset(head, 0, sizeof(head));
	memset(keys, 0, sizeof(keys));
	memset(data, 0, sizeof(data));
	h = (struct SfoHeader*) head;
	e = (struct SfoEntry*)  (head+sizeof(struct SfoHeader));
	k = keys;
	d = data;
	put_le(&h->magic, PSF_MAGIC, sizeof(h->magic));
	put_le(&h->version, PSF_VERSION, sizeof(h->version));
	count = 0;

	for(i = 0; i < MAX_OPTIONS && g_vals[i].name; i++)
	{
		size_t keysize = strlen(g_vals[i].name) + 1;
		size_t valsize = 4;
		size_t totalsize = 4;
		size_t limit = string_limit(g_vals[i].name);

		if (g_vals[i].type == PSF_TYPE_STR) {
			if (is_dword_field(g_vals[i].name)) {
				fprintf(stderr, "Expected DWORD: %s\n", g_vals[i].name);
				return 1;
			}
			valsize = strlen(g_vals[i].data) + 1;
			if ((limit && valsize > limit) || valsize > sizeof(data)) {
				fprintf(stderr, "String too long: %s\n", g_vals[i].name);
				return 1;
			}
			if (limit && !valid_utf8((const unsigned char *)g_vals[i].data)) {
				fprintf(stderr, "Invalid UTF-8: %s\n", g_vals[i].name);
				return 1;
			}
			totalsize = (valsize + 3) & ~(size_t)3;
		} else if (limit) {
			fprintf(stderr, "Expected string: %s\n", g_vals[i].name);
			return 1;
		}
		if (keysize > sizeof(keys) - (size_t)(k - keys) ||
		    totalsize > sizeof(data) - (size_t)(d - data)) {
			fprintf(stderr, "SFO key or data table is too large\n");
			return 1;
		}

		put_le(&h->count, ++count, sizeof(h->count));
		put_le(&e->nameofs, k-keys, sizeof(e->nameofs));
		put_le(&e->dataofs, d-data, sizeof(e->dataofs));
		e->alignment = 4;
		e->type = g_vals[i].type;
		put_le(&e->valsize, valsize, sizeof(e->valsize));
		put_le(&e->totalsize, totalsize, sizeof(e->totalsize));

		memcpy(k, g_vals[i].name, keysize);
		k += keysize;
		if(e->type == PSF_TYPE_VAL)
		{
			put_le(d, g_vals[i].value, 4);
		}
		else
		{
			memcpy(d, g_vals[i].data, valsize);
		}
		d += totalsize;
		e++;
	}


	keyofs = (char*)e - head;
	put_le(&h->keyofs, keyofs, sizeof(h->keyofs));
	k += (4 - ((size_t)(k - keys) & 3)) & 3;
	
	put_le(&h->valofs, keyofs + (k-keys), sizeof(h->valofs));

	fp = fopen(g_filename, "wb");
	if(fp == NULL)
	{
		fprintf(stderr, "Cannot open filename %s\n", g_filename);
		return 1;
	}

	if (fwrite(head, 1, (char*)e-head, fp) != (size_t)((char*)e-head) ||
	    fwrite(keys, 1, k-keys, fp) != (size_t)(k-keys) ||
	    fwrite(data, 1, d-data, fp) != (size_t)(d-data)) {
		fprintf(stderr, "Cannot write filename %s\n", g_filename);
		fclose(fp);
		return 1;
	}
	if (fclose(fp) != 0) {
		fprintf(stderr, "Cannot close filename %s\n", g_filename);
		return 1;
	}

	return 0;
}
