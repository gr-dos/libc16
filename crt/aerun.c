/* The atexit functions' runner, for tmpfile's termination routine -
 * libc16 (docs/spec/stdio.md, "Temporary files"; docs/spec/startup.md,
 * "atexit"). Data only: atexit (crt/atexit.asm) points it at its
 * termination routine when it registers a function, and tmpexit
 * (crt/tmpexit.asm) calls that first, when it is not null, so that the
 * atexit functions run before the temporary files are closed whatever
 * the order of the termination table. The routine calls each function
 * once, so it does nothing when the table reaches it again. */

void (*__libc16_aerun)(void);
