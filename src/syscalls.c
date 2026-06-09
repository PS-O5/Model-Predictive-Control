#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>

#undef errno
extern int errno;

// We declare these as __weak so we can override them later if needed
__attribute__((weak)) int _read(int file, char *ptr, int len) {
    return 0;
}

__attribute__((weak)) int _write(int file, char *ptr, int len) {
    // Phase 2/3: We will replace this loop with HAL_UART_Transmit
    // so printf() actually sends data over the USB/Serial cable.
    for (int i = 0; i < len; i++) {
        // ITM_SendChar(*ptr++); // Useful if using ST-Link SWV Trace
    }
    return len;
}

__attribute__((weak)) int _close(int file) {
    return -1;
}

__attribute__((weak)) int _fstat(int file, struct stat *st) {
    st->st_mode = S_IFCHR;
    return 0;
}

__attribute__((weak)) int _isatty(int file) {
    return 1;
}

__attribute__((weak)) int _lseek(int file, int ptr, int dir) {
    return 0;
}

__attribute__((weak)) void _exit(int status) {
    while (1) {} // Halt the processor
}

__attribute__((weak)) void _kill(int pid, int sig) {
    return;
}

__attribute__((weak)) int _getpid(void) {
    return -1;
}

// Required if your math libraries try to allocate memory on the heap
__attribute__((weak)) caddr_t _sbrk(int incr) {
    extern char end; // Defined by the linker script
    static char *heap_end;
    char *prev_heap_end;

    if (heap_end == 0) {
        heap_end = &end;
    }
    prev_heap_end = heap_end;
    heap_end += incr;
    return (caddr_t) prev_heap_end;
}
