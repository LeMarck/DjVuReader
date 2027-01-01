// Packaged only in the CI rollback fixture. Both staging checks must pass.
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
    if (argc == 2 && strcmp(argv[1], "--check-tls") == 0)
        return 0;
    if (argc == 3 && strcmp(argv[1], "--updated") == 0) {
        FILE *marker = fopen("started.flag", "w");
        if (marker)
            fclose(marker);
    }
    return 1;
}
