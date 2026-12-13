#include "loader.h"

int elf_magic_num_check(char *ELF_file) {
    int fd = open(ELF_file, O_RDONLY);
    if (fd == -1) {
        perror("Failed to open ELF file");
        return 1;
    }

    Elf32_Ehdr ehdr;
    ssize_t bytes_read = read(fd, &ehdr, sizeof(ehdr));
    close(fd);

    if (bytes_read != sizeof(ehdr) ||
        memcmp(ehdr.e_ident, ELFMAG, SELFMAG) != 0) {
        fprintf(stderr, "Invalid ELF header\n");
        return 1;
    }

    if (ehdr.e_ident[EI_CLASS] != ELFCLASS32 ||
        ehdr.e_ident[EI_DATA] != ELFDATA2LSB ||
        ehdr.e_type != ET_EXEC || ehdr.e_machine != EM_386 ||
        ehdr.e_ident[EI_VERSION] != EV_CURRENT ||
        ehdr.e_version != EV_CURRENT) {
        fprintf(stderr, "Unsupported ELF executable\n");
        return 1;
    }

    return 0;
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <ELF Executable>\n", argv[0]);
        return EXIT_FAILURE;
    }

    if (elf_magic_num_check(argv[1]) != 0)
        return EXIT_FAILURE;

    load_and_run_elf(argv);
    loader_cleanup();
    return 0;
}
