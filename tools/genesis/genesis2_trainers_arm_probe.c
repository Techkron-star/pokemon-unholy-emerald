#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba/gba/core.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static void quiet(struct mLogger *l, int c, enum mLogLevel level, const char *fmt, va_list a)
{ (void)l; (void)c; if (level == mLOG_FATAL) vfprintf(stderr,fmt,a); }
int main(int argc, char **argv)
{
    struct mLogger logger = {.log=quiet};mLogSetDefaultLogger(&logger);
    assert(argc==4);
    struct mCore *core=GBACoreCreate();assert(core && core->init(core));
    mCoreInitConfig(core,NULL);core->opts.useBios=false;core->opts.skipBios=true;
    assert(mCoreLoadFile(core,argv[1]));core->reset(core);
    core->busWrite16(core,0x04000204,0x40B4);core->busWrite16(core,0x04000208,0);
    uint32_t fn=strtoul(argv[2],NULL,16),stop=0x03007E00;
    assert(core->writeRegister(core,"cpsr",fn&1u?0xFF:0xDF));
    assert(core->writeRegister(core,"sp",0x03007C00));
    assert(core->writeRegister(core,"lr",stop|1));assert(core->writeRegister(core,"pc",fn&~1u));
    int32_t pc=0,result=0;unsigned steps=0;
    do {
        core->step(core);assert(core->readRegister(core,"pc",&pc));
        if((uint32_t)pc==(strtoul(argv[3],NULL,16)&~1u)+2u || ++steps>=50000000u){
            fprintf(stderr,"trainer ARM assertion/timeout PC %08x, check %u\n",(unsigned)pc,core->busRead32(core,0x40150000));
            return 1;
        }
    }while((uint32_t)pc!=stop+2u);
    assert(core->readRegister(core,"r0",&result));
    if(result)fprintf(stderr,"trainer ARM fixture failed, line %u\n",(unsigned)result);
    else puts("PASS ARM trainer ecology: 42 real encrypted Pokemon, native learnsets, abilities/genders, level/IV/EV/items and RNG-free adaptation");
    core->unloadROM(core);mCoreConfigDeinit(&core->config);core->deinit(core);
    return !!result;
}
