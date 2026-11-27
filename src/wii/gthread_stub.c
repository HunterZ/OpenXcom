/*
 * Stub for __gthread_active_p on bare-metal Wii.
 *
 * This symbol is normally provided by glibc's libpthread. On the Wii
 * (devkitPPC / newlib) there is no threading library, so we provide a
 * stub that reports the system as single-threaded.
 *
 * __is_single_threaded() in libstdc++ calls __gthread_active_p() to
 * determine whether the threading library is active. Returning 0
 * (false) tells the runtime that no threads exist, which is correct
 * for a bare-metal single-threaded environment.
 */

int __gthread_active_p(void)
{
    return 0;
}
