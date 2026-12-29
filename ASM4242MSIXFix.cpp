// ASM4242 xHCI (1b21:2426): MSI is not delivered, MSI-X is. macOS picks MSI for non-Ethernet devices.
// Ask IOPCIFamily for MSI-X during probe, then decline, so that Apple's xHCI driver attaches as usual.
#include <IOKit/IOService.h>
#include <IOKit/IOLib.h>
#include <IOKit/pci/IOPCIDevice.h>
#include <IOKit/IOWorkLoop.h>
#include <IOKit/IOTimerEventSource.h>
#include <libkern/OSByteOrder.h>

class ASM4242MSIXFix : public IOService {
    OSDeclareDefaultStructors(ASM4242MSIXFix)
public:
    IOService *probe(IOService *provider, SInt32 *score) override;
};
OSDefineMetaClassAndStructors(ASM4242MSIXFix, IOService)

IOService *ASM4242MSIXFix::probe(IOService *provider, SInt32 *) {
    IOPCIDevice *pci = OSDynamicCast(IOPCIDevice, provider);
    if (pci) {
        IOReturn ret = pci->configureInterrupts(kIOInterruptTypePCIMessagedX, 1, 1);
        pci->setProperty("ASM4242MSIXFix", static_cast<uint32_t>(ret), 32);
        IOLog("ASM4242MSIXFix: configureInterrupts(MSI-X) = 0x%08x\n", ret);
    }
    return nullptr;
}

// Apple's xHCI driver posts transfer events to interrupter 1 but only services one vector. With MSI-X,
// interrupter n uses table entry n, so point entries 1-7 at the same message as entry 0.
class ASM4242MSIXMirror : public IOService {
    OSDeclareDefaultStructors(ASM4242MSIXMirror)
    IOPCIDevice *pci = nullptr;
    IOMemoryMap *map = nullptr;
    IOWorkLoop *wl = nullptr;
    IOTimerEventSource *timer = nullptr;
    uint32_t writes = 0;
    static void tick(OSObject *owner, IOTimerEventSource *t);
public:
    bool start(IOService *provider) override;
};
OSDefineMetaClassAndStructors(ASM4242MSIXMirror, IOService)

void ASM4242MSIXMirror::tick(OSObject *owner, IOTimerEventSource *t) {
    ASM4242MSIXMirror *me = OSDynamicCast(ASM4242MSIXMirror, owner);
    if (!me) return;
    // only while powered (D0), decoding memory and with MSI-X enabled by macOS
    if (!(me->pci->configRead16(static_cast<IOByteCount>(0x7c)) & 3) &&
        (me->pci->configRead16(kIOPCIConfigCommand) & 2) &&
        (me->pci->configRead16(static_cast<IOByteCount>(0x6a)) & 0x8000)) {
        volatile uint32_t *e = reinterpret_cast<volatile uint32_t *>(me->map->getVirtualAddress() + 0x2000);
        uint32_t lo = e[0], hi = e[1], data = e[2];
        if (lo != 0 && lo != 0xffffffffU && !(e[3] & 1)) {
            for (int i = 1; i < 8; i++) {
                volatile uint32_t *d = e + i * 4;
                if (d[0] == lo && d[1] == hi && d[2] == data && !(d[3] & 1)) continue;
                d[3] = 1;
                d[0] = lo; d[1] = hi; d[2] = data;
                OSSynchronizeIO();
                d[3] = 0;
                me->setProperty("MirrorWrites", ++me->writes, 32);
            }
        }
    }
    t->setTimeoutMS(50);
}

bool ASM4242MSIXMirror::start(IOService *provider) {
    pci = OSDynamicCast(IOPCIDevice, provider);
    if (!pci || !IOService::start(provider)) return false;
    map = pci->mapDeviceMemoryWithRegister(kIOPCIConfigBaseAddress0, kIOInhibitCache);
    wl = IOWorkLoop::workLoop();
    timer = IOTimerEventSource::timerEventSource(this, tick);
    if (!map || !wl || !timer || wl->addEventSource(timer) != kIOReturnSuccess) return false;
    registerService();
    timer->setTimeoutMS(50);
    return true;
}
