#include "loader.h"
#include <sys/stat.h>
#include <stdint.h>

static Elf32_Ehdr *ehdr = NULL;
static Elf32_Phdr *phdr = NULL;
static int fd = -1;
static char *PT_LOAD_mem = NULL;
static size_t mapped_size = 0;

void loader_cleanup(void) {
    if (PT_LOAD_mem != NULL && PT_LOAD_mem != MAP_FAILED)
        munmap(PT_LOAD_mem, mapped_size);
    PT_LOAD_mem = NULL;
    mapped_size = 0;

    free(ehdr);
    ehdr = NULL;
    free(phdr);
    phdr = NULL;

    if (fd >= 0)
        close(fd);
    fd = -1;
}

static void fail(const char *message) {
    fprintf(stderr, "%s\n", message);
    loader_cleanup();
    exit(EXIT_FAILURE);
}

static void system_fail(const char *message) {
    perror(message);
    loader_cleanup();
    exit(EXIT_FAILURE);
}

void load_and_run_elf(char **exe) {
    fd = open(exe[1], O_RDONLY);
    if (fd == -1)
        system_fail("Failed to open ELF file");

    struct stat st;
    if (fstat(fd, &st) == -1)
        system_fail("fstat failed");

    ehdr = malloc(sizeof(*ehdr));
    if (!ehdr)
        system_fail("ELF header allocation failed");

    if (read(fd, ehdr, sizeof(*ehdr)) != sizeof(*ehdr))
        fail("Could not read ELF header");

    if (memcmp(ehdr->e_ident, ELFMAG, SELFMAG) != 0 ||
        ehdr->e_ident[EI_CLASS] != ELFCLASS32 ||
        ehdr->e_ident[EI_DATA] != ELFDATA2LSB ||
        ehdr->e_type != ET_EXEC || ehdr->e_machine != EM_386 ||
        ehdr->e_ident[EI_VERSION] != EV_CURRENT ||
        ehdr->e_version != EV_CURRENT ||
        ehdr->e_ehsize != sizeof(*ehdr) ||
        ehdr->e_phnum == 0 || ehdr->e_phentsize != sizeof(*phdr))
        fail("Invalid or unsupported ELF header");

    size_t table_size = (size_t)ehdr->e_phnum * sizeof(*phdr);
    if ((uint64_t)ehdr->e_phoff + table_size > (uint64_t)st.st_size)
        fail("Invalid program header table bounds");

    if (lseek(fd, ehdr->e_phoff, SEEK_SET) == (off_t)-1)
        system_fail("Program header seek failed");

    phdr = malloc(table_size);
    if (!phdr)
        system_fail("Program header allocation failed");

    if (read(fd, phdr, table_size) != (ssize_t)table_size)
        fail("Could not read program headers");

    Elf32_Phdr *segment = NULL;
    for (int i = 0; i < ehdr->e_phnum; i++) {
        if (phdr[i].p_type == PT_INTERP || phdr[i].p_type == PT_DYNAMIC)
            fail("Dynamic linking is not supported");

        if (phdr[i].p_type == PT_LOAD &&
            ehdr->e_entry >= phdr[i].p_vaddr &&
            (uint64_t)ehdr->e_entry < (uint64_t)phdr[i].p_vaddr + phdr[i].p_memsz)
            segment = &phdr[i];
    }

    if (!segment)
        fail("No loadable segment contains the entry point");

    if (segment->p_memsz == 0 || segment->p_filesz > segment->p_memsz ||
        (uint64_t)segment->p_offset + segment->p_filesz > (uint64_t)st.st_size ||
        !(segment->p_flags & PF_X) ||
        ehdr->e_entry - segment->p_vaddr >= segment->p_filesz)
        fail("Invalid executable segment");

    mapped_size = segment->p_memsz;
    PT_LOAD_mem = mmap(NULL, mapped_size, PROT_READ | PROT_WRITE,
                       MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    if (PT_LOAD_mem == MAP_FAILED)
        system_fail("mmap failed");

    if (lseek(fd, segment->p_offset, SEEK_SET) == (off_t)-1)
        system_fail("Segment seek failed");

    if (read(fd, PT_LOAD_mem, segment->p_filesz) != (ssize_t)segment->p_filesz)
        fail("Could not read segment data");

    int prot = 0;
    if (segment->p_flags & PF_R) prot |= PROT_READ;
    if (segment->p_flags & PF_W) prot |= PROT_WRITE;
    if (segment->p_flags & PF_X) prot |= PROT_EXEC;

    if (mprotect(PT_LOAD_mem, mapped_size, prot) == -1)
        system_fail("mprotect failed");

    void *entry = PT_LOAD_mem + (ehdr->e_entry - segment->p_vaddr);
    int (*start)(void) = (int (*)(void))entry;
    printf("User _start return value = %d\n", start());
}
