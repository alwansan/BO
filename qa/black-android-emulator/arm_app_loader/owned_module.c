/* Fixed owned synthetic module; never directly linked into the JNI library. */
#include <stdint.h>
#if !defined(__aarch64__)
#error This probe is intentionally AArch64 only.
#endif
__attribute__((visibility("default")))
uint32_t blacklab_owned_module_step_v1(uint32_t op,uint32_t value) {
    static uint32_t state;
    if(op==0)return UINT32_C(4101);
    if(op==1)return state;
    if(op==2&&(value==111||value==222||value==333)){state=value;return state;}
    return UINT32_MAX;
}
