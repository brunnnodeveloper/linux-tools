#![cfg_attr(not(test), no_std)]

#[cfg(not(test))]
#[panic_handler]
fn panic(_: &core::panic::PanicInfo) -> ! {
    extern "C" { fn abort() -> !; }
    unsafe { abort() }
}

fn corresponde(texto: &[u8], termo: &[u8]) -> bool {
    let mut letras = texto.iter();
    termo.iter().all(|c| letras.any(|b| b.eq_ignore_ascii_case(c)))
}

// O C mantém ambas as strings terminadas em NUL vivas durante a chamada.
#[no_mangle]
pub unsafe extern "C" fn fuzzy(texto: *const i8, termo: *const i8) -> bool {
    use core::ffi::CStr;
    corresponde(CStr::from_ptr(texto.cast()).to_bytes(),
                CStr::from_ptr(termo.cast()).to_bytes())
}

#[cfg(test)]
#[test]
fn ordem_e_repeticao() {
    assert!(corresponde(b"Monitor.c", b"mtr"));
    assert!(!corresponde(b"Monitor.c", b"rtm"));
    assert!(!corresponde(b"Monitor.c", b"tt"));
}
