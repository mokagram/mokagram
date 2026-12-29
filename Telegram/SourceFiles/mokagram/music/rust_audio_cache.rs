#[repr(C)]
pub struct RustAudioCacheEntry {
    size: i64,
    is_protected: u8,
    should_delete: u8,
}

/// # Safety
/// For nonzero `count`, `entries` must point to `count` initialized, exclusively
/// accessible entries in one allocation for the duration of this call.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn mokagram_rust_trim_audio_cache(
    entries: *mut RustAudioCacheEntry,
    count: usize,
    max_bytes: i64,
    max_files: usize,
) -> u8 {
    if count == 0 {
        return 0;
    }
    // SAFETY: The caller provides an exclusive array and the empty case returned above.
    let entries = unsafe { core::slice::from_raw_parts_mut(entries, count) };
    let mut total_size = 0i64;
    let mut kept_count = 0;
    for entry in entries.iter().filter(|entry| entry.is_protected != 0) {
        total_size = total_size.saturating_add(entry.size);
        kept_count += 1;
    }
    let needs_retry = total_size > max_bytes || kept_count > max_files;
    for entry in entries {
        if entry.is_protected != 0 {
            entry.should_delete = 0;
            continue;
        }
        if kept_count >= max_files {
            entry.should_delete = 1;
            continue;
        }
        let new_size = total_size.saturating_add(entry.size);
        if new_size <= max_bytes {
            entry.should_delete = 0;
            total_size = new_size;
            kept_count += 1;
        } else {
            entry.should_delete = 1;
        }
    }
    u8::from(needs_retry)
}

#[cfg(test)]
mod tests {
    use super::*;

    const MAX_BYTES: i64 = 1024 * 1024 * 1024;
    const MAX_FILES: usize = 400;

    fn entry(size: i64, protected: bool) -> RustAudioCacheEntry {
        RustAudioCacheEntry {
            size,
            is_protected: u8::from(protected),
            should_delete: 1,
        }
    }

    fn trim(entries: &mut [RustAudioCacheEntry]) -> u8 {
        // SAFETY: The slice is exclusive and its length matches its allocation.
        unsafe {
            mokagram_rust_trim_audio_cache(entries.as_mut_ptr(), entries.len(), MAX_BYTES, MAX_FILES)
        }
    }

    #[test]
    fn protected_and_pending_sizes_alone_drive_retry() {
        let mut entries = [entry(MAX_BYTES, true), entry(0, false), entry(1, true)];
        assert_eq!(trim(&mut entries), 1);
        assert_eq!(entries.map(|entry| entry.should_delete), [0, 1, 0]);

        let mut entries = [entry(MAX_BYTES + 1, true), entry(1, false)];
        assert_eq!(trim(&mut entries), 1);
        assert_eq!(entries.map(|entry| entry.should_delete), [0, 1]);
    }

    #[test]
    fn protected_count_uses_strict_retry_threshold() {
        let mut entries = core::array::from_fn::<_, { MAX_FILES + 2 }, _>(|index| {
            entry(0, index != 0 && index <= MAX_FILES)
        });
        assert_eq!(trim(&mut entries), 0);
        assert_eq!(entries[0].should_delete, 1);
        assert_eq!(entries[MAX_FILES].should_delete, 0);
        assert_eq!(entries[MAX_FILES + 1].should_delete, 1);
        entries[MAX_FILES + 1].is_protected = 1;
        assert_eq!(trim(&mut entries), 1);
        assert_eq!(entries[MAX_FILES + 1].should_delete, 0);
    }

    #[test]
    fn newer_small_files_win_and_older_files_can_fit_after_rejection() {
        let mut entries = [
            entry(2, false),
            entry(3, false),
            entry(6, false),
            entry(5, false),
            entry(MAX_BYTES - 10, true),
            entry(1, false),
        ];
        assert_eq!(trim(&mut entries), 0);
        assert_eq!(entries.map(|entry| entry.should_delete), [0, 0, 1, 0, 0, 1]);
    }
}
