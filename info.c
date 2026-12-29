#include <mach/mach_types.h>
extern kern_return_t _start(kmod_info_t *ki, void *data);
extern kern_return_t _stop(kmod_info_t *ki, void *data);
__private_extern__ kern_return_t (*_realmain)(kmod_info_t *, void *) = 0;
__private_extern__ kern_return_t (*_antimain)(kmod_info_t *, void *) = 0;
__private_extern__ int _kext_apple_cc = __APPLE_CC__;
KMOD_EXPLICIT_DECL(local.ASM4242MSIXFix, "2.1.0", _start, _stop)
