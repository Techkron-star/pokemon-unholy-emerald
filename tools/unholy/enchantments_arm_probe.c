#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba/core/timing.h>
#include <mgba/gba/core.h>
#include <mgba/internal/gba/gba.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static void quiet(struct mLogger *l, int c, enum mLogLevel level, const char *fmt, va_list a) { (void)l; (void)c; if (level == mLOG_FATAL) vfprintf(stderr, fmt, a); }
int main(int argc, char **argv)
{
    struct mLogger logger = {.log = quiet}; mLogSetDefaultLogger(&logger);
    assert(argc == 4);
    struct mCore *core = GBACoreCreate(); assert(core && core->init(core));
    mCoreInitConfig(core, NULL); core->opts.useBios = false; core->opts.skipBios = true;
    assert(mCoreLoadFile(core, argv[1])); core->reset(core);
    core->busWrite16(core, 0x04000204, 0x40B4); core->busWrite16(core, 0x04000208, 0);
    uint32_t fn = strtoul(argv[2], NULL, 16), stop = 0x03007E00;
    assert(core->writeRegister(core, "cpsr", fn & 1u ? 0xFF : 0xDF));
    assert(core->writeRegister(core, "sp", 0x03007C00));
    assert(core->writeRegister(core, "lr", stop | 1)); assert(core->writeRegister(core, "pc", fn & ~1u));
    int32_t pc = 0, result = 0; unsigned steps = 0;
    do {
        core->step(core); assert(core->readRegister(core, "pc", &pc));
        if ((uint32_t)pc == (strtoul(argv[3], NULL, 16) & ~1u) + 2u || ++steps >= 50000000) {
            int32_t r0 = 0, r1 = 0; core->readRegister(core, "r0", &r0); core->readRegister(core, "r1", &r1);
            fprintf(stderr, "native assertion/timeout at PC %08x, last check %u, r0 %08x r1 %08x\n", (unsigned)pc, core->busRead32(core, 0x40150000), (unsigned)r0, (unsigned)r1);
            return 1;
        }
    } while ((uint32_t)pc != stop + 2);
    assert(core->readRegister(core, "r0", &result));
    if (result) fprintf(stderr, "FAIL native enchantment fixture, source line %u\n", (unsigned)result);
    else puts("PASS ARM enchantments: real encrypted mon codec, bag, PC movement, clone refusal, equipment transaction, five passive effects and CRC");
    core->unloadROM(core); mCoreConfigDeinit(&core->config); core->deinit(core);
    return !!result;
}
