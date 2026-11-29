/*
 * Stub for __gthread_active_p on bare-metal Wii.
 *
 * This symbol is normally provided by glibc's libpthread. On the Wii
 * (devkitPPC / newlib) there is no pthread library, so we provide a
 * stub.
 *
 * __is_single_threaded() in libstdc++ calls __gthread_active_p() to
 * determine whether the threading library is active.
 *
 * CRITICAL: Must return 1 (true) on the Wii. SDL-Wii spawns LWP
 * background threads (event thread, timer thread) via libogc. If this
 * returns 0, newlib disables its heap mutex (__malloc_lock /
 * __malloc_unlock become no-ops), allowing concurrent unsynchronized
 * heap mutations from the LWP threads to corrupt the freelist,
 * causing a data access exception in _malloc_r.
 *
 * Returning 1 enables newlib's heap locking, which serializes all
 * malloc/free calls across the main thread and LWP background threads.
 */

int __gthread_active_p(void)
{
    return 1;
}
