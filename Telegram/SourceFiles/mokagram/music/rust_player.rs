// Mokagram: music runtime and policies called through a C ABI.
#![cfg_attr(not(test), no_std)]

mod rust_audio_cache;
pub mod rust_audio_runtime;
mod rust_lrc_scan;
mod rust_lyrics_match;
mod rust_queue_policy;
mod rust_recommendation_rank;
mod rust_timeline;

#[cold]
fn invalid_ffi() -> ! {
    unsafe extern "C" {
        fn abort() -> !;
    }
    // SAFETY: the host links libc; abort never returns or unwinds into C++.
    unsafe { abort() }
}

// Use libc for bounds failures instead of linking another toolchain's core.
#[inline]
fn ffi_get<T, I: core::slice::SliceIndex<[T]>>(values: &[T], index: I) -> &I::Output {
    values.get(index).unwrap_or_else(|| invalid_ffi())
}

#[inline]
fn ffi_get_mut<T>(values: &mut [T], index: usize) -> &mut T {
    values.get_mut(index).unwrap_or_else(|| invalid_ffi())
}

#[cfg(not(test))]
#[panic_handler]
fn panic(_: &core::panic::PanicInfo) -> ! {
    invalid_ffi()
}
