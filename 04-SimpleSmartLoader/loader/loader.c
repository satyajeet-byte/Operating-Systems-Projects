#define _GNU_SOURCE
#define _FILE_OFFSET_BITS 64
#include "loader.h"
#include <signal.h>
#include <stdint.h>
#include <sys/stat.h>
#include <errno.h>

#define PAGE_SIZE 4096u

static Elf32_Ehdr ehdr;
static Elf32_Phdr *phdr;
static int fd = -1;
static unsigned char *mapped;
static size_t total_page_fault;
static size_t total_page_alloc;
static uint64_t total_internal_frags;
static struct sigaction old_action;
static int handler_installed;

void loader_cleanup(void) {
    if (handler_installed) {
        sigaction(SIGSEGV, &old_action, NULL);
        handler_installed = 0;
    }
    if (mapped) {
        for (size_t i = 0; i < (1u << 20); i++) {
            if (mapped[i])
                munmap((void *)(uintptr_t)(i * PAGE_SIZE), PAGE_SIZE);
        }
        free(mapped);
        mapped = NULL;
    }
    free(phdr);
    phdr = NULL;
    if (fd >= 0) close(fd);
    fd = -1;
}

static void fail(const char *message) {
    fprintf(stderr, "%s\n", message);
    loader_cleanup();
    exit(EXIT_FAILURE);
}

static int read_exact(void *buffer, size_t size, off_t offset) {
    unsigned char *p = buffer;
    while (size > 0) {
        ssize_t n = pread(fd, p, size, offset);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return -1;
        p += n;
        offset += n;
        size -= (size_t)n;
    }
    return 0;
}

static void fault_fail(void) {
    static const char message[] = "Cannot handle segmentation fault\n";
    (void)write(STDERR_FILENO, message, sizeof(message) - 1);
    _exit(EXIT_FAILURE);
}

static uint64_t page_down(uint64_t address) {
    return address & ~((uint64_t)PAGE_SIZE - 1);
}

static uint64_t page_up(uint64_t address) {
    return page_down(address + PAGE_SIZE - 1);
}

static void segv_handler(int sig, siginfo_t *info, void *context) {
    (void)sig;
    (void)context;
    uint64_t address = (uintptr_t)info->si_addr;
    if (info->si_code != SEGV_MAPERR || address > UINT32_MAX)
        fault_fail();

    uint64_t page = page_down(address);
    size_t index = (size_t)(page / PAGE_SIZE);
    if (mapped[index]) fault_fail();

    for (size_t i = 0; i < ehdr.e_phnum; i++) {
        Elf32_Phdr *seg = &phdr[i];
        uint64_t start = seg->p_vaddr;
        uint64_t end = start + seg->p_memsz;
        if (seg->p_type != PT_LOAD || address < start || address >= end)
            continue;

        total_page_fault++;
        void *target = (void *)(uintptr_t)page;
        void *mem = mmap(target, PAGE_SIZE, PROT_READ | PROT_WRITE,
                         MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
        if (mem == MAP_FAILED || mem != target) fault_fail();

        uint64_t first = page > start ? page : start;
        uint64_t last = page + PAGE_SIZE < end ? page + PAGE_SIZE : end;
        uint64_t file_end = start + seg->p_filesz;
        uint64_t copy_end = last < file_end ? last : file_end;
        if (copy_end > first &&
            read_exact((char *)mem + (first - page), (size_t)(copy_end - first),
                       (off_t)((uint64_t)seg->p_offset + first - start)) != 0)
            fault_fail();

        int prot = 0;
        if (seg->p_flags & PF_R) prot |= PROT_READ;
        if (seg->p_flags & PF_W) prot |= PROT_WRITE;
        if (seg->p_flags & PF_X) prot |= PROT_EXEC;
        if (mprotect(mem, PAGE_SIZE, prot) == -1) fault_fail();

        mapped[index] = 1;
        total_page_alloc++;
        total_internal_frags += PAGE_SIZE - (last - first);
        return;
    }
    fault_fail();
}

void load_and_run_elf(char **exe) {
    fd = open(exe[1], O_RDONLY);
    if (fd == -1) fail("Could not open ELF file");
    struct stat st;
    if (fstat(fd, &st) == -1 || st.st_size < 0)
        fail("Could not determine ELF file size");
    if (sysconf(_SC_PAGESIZE) != PAGE_SIZE)
        fail("Only 4 KB pages are supported");

    if (read_exact(&ehdr, sizeof(ehdr), 0) != 0 ||
        memcmp(ehdr.e_ident, ELFMAG, SELFMAG) != 0 ||
        ehdr.e_ident[EI_CLASS] != ELFCLASS32 ||
        ehdr.e_ident[EI_DATA] != ELFDATA2LSB ||
        ehdr.e_ident[EI_VERSION] != EV_CURRENT ||
        ehdr.e_version != EV_CURRENT || ehdr.e_machine != EM_386 ||
        ehdr.e_type != ET_EXEC || ehdr.e_ehsize != sizeof(ehdr) ||
        ehdr.e_phnum == 0 || ehdr.e_phentsize != sizeof(*phdr))
        fail("Invalid or unsupported ELF header");

    size_t table_size = (size_t)ehdr.e_phnum * sizeof(*phdr);
    if ((uint64_t)ehdr.e_phoff + table_size > (uint64_t)st.st_size)
        fail("Invalid program header table bounds");
    phdr = malloc(table_size);
    if (!phdr || read_exact(phdr, table_size, ehdr.e_phoff) != 0)
        fail("Could not read program headers");

    int entry_valid = 0;
    for (size_t i = 0; i < ehdr.e_phnum; i++) {
        Elf32_Phdr *seg = &phdr[i];
        if (seg->p_type == PT_INTERP || seg->p_type == PT_DYNAMIC)
            fail("Dynamic linking is not supported");
        if (seg->p_type != PT_LOAD) continue;
        uint64_t start = seg->p_vaddr;
        uint64_t end = start + seg->p_memsz;
        if (seg->p_filesz > seg->p_memsz || end > (UINT64_C(1) << 32) ||
            (uint64_t)seg->p_offset + seg->p_filesz > (uint64_t)st.st_size ||
            (seg->p_vaddr % PAGE_SIZE != seg->p_offset % PAGE_SIZE))
            fail("Invalid loadable segment");
        if (!seg->p_memsz) continue;
        for (size_t j = 0; j < i; j++) {
            Elf32_Phdr *prev = &phdr[j];
            if (prev->p_type == PT_LOAD && prev->p_memsz &&
                page_down(start) < page_up((uint64_t)prev->p_vaddr + prev->p_memsz) &&
                page_down(prev->p_vaddr) < page_up(end))
                fail("Overlapping segment pages are not supported");
        }
        if ((seg->p_flags & PF_X) && ehdr.e_entry >= start &&
            ehdr.e_entry < start + seg->p_filesz)
            entry_valid = 1;
    }
    if (!entry_valid) fail("Invalid executable entry point");

    mapped = calloc(1u << 20, 1);
    if (!mapped) fail("Could not allocate page tracking table");
    total_page_fault = total_page_alloc = 0;
    total_internal_frags = 0;

    struct sigaction sa = {0};
    sa.sa_sigaction = segv_handler;
    sa.sa_flags = SA_SIGINFO;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGSEGV, &sa, &old_action) == -1)
        fail("Could not install SIGSEGV handler");
    handler_installed = 1;

    int (*start)(void) = (int (*)(void))(uintptr_t)ehdr.e_entry;
    int result = start();
    printf("User _start return value = %d\n", result);
    printf("Total number of Page Faults: %zu\n", total_page_fault);
    printf("Total number of Page Allocations: %zu\n", total_page_alloc);
    printf("Total amount of Internal Fragmentation in KB.: %.2f KB\n",
           total_internal_frags / 1024.0);
}
