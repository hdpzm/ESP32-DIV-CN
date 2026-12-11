# Diagnostic nudges for QEMU. The firmware image is untouched.
# (a) [only needed for the OFFICIAL image or builds without the static-init fix; the release firmware no longer needs it]
#     QEMU resets CPENABLE=0 and nothing in the boot chain sets it; the FPU is used by a global
#     constructor before the FreeRTOS scheduler runs (IDF panics there: "Coprocessor exception outside a thread").
hbreak *0x403c98d4          # 2nd-stage bootloader entry (same address in the official image and in this build)
continue
set $cpenable = 1
delete
# (b) QEMU has no LEDC model: LEDC registers read back 0, so ledc_get_freq() divides by zero.
hbreak ledc_get_freq
continue
return 5000
continue
