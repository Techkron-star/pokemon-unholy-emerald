/* Interactive headless smoke test of the real title/menu, never user saves. */
#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba/gba/core.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void quiet(struct mLogger*l,int c,enum mLogLevel level,const char*f,va_list a){(void)l;(void)c;if(level==mLOG_FATAL)vfprintf(stderr,f,a);}
int main(int argc,char **argv){
 struct mLogger logger={.log=quiet};mLogSetDefaultLogger(&logger);
 assert(argc==2);setvbuf(stdout,NULL,_IOLBF,0);
 struct mCore *c=GBACoreCreate();assert(c&&c->init(c));mCoreInitConfig(c,NULL);c->opts.useBios=false;c->opts.skipBios=true;
 mColor *video=calloc(240*160,sizeof(*video));assert(video);c->setVideoBuffer(c,video,240);
 assert(mCoreLoadFile(c,argv[1]));c->reset(c);char command[32],path[512];unsigned n,key,address;
 puts("boot probe ready");
 while(scanf("%31s",command)==1){
  if(!strcmp(command,"run")){assert(scanf("%u",&n)==1);while(n--)c->runFrame(c);puts("ran");}
  else if(!strcmp(command,"press")){assert(scanf("%u%u",&key,&n)==2);c->addKeys(c,key);while(n--)c->runFrame(c);c->clearKeys(c,1023);for(unsigned release=0;release<4;++release)c->runFrame(c);puts("pressed");}
  else if(!strcmp(command,"snap")){assert(scanf("%511s",path)==1);FILE*f=fopen(path,"wb");assert(f);fwrite(video,sizeof(*video),240*160,f);fclose(f);puts("snapshot");}
  else if(!strcmp(command,"read")){assert(scanf("%x",&address)==1);printf("%08x\n",c->busRead32(c,address));}
  else if(!strcmp(command,"write")){assert(scanf("%x%x",&address,&key)==2);c->busWrite32(c,address,key);puts("written");}
  else if(!strcmp(command,"dump")){assert(scanf("%x%u%511s",&address,&n,path)==3);FILE*f=fopen(path,"wb");assert(f);for(unsigned i=0;i<n;++i)fputc(c->busRead8(c,address+i),f);fclose(f);puts("dumped");}
  else if(!strcmp(command,"call")){
   assert(scanf("%x%x",&address,&key)==2);int32_t saved[16],cpsr=0,pc=0,retval=0;char reg[8];
   for(unsigned i=0;i<16;++i){snprintf(reg,sizeof(reg),"r%u",i);assert(c->readRegister(c,reg,&saved[i]));}
   assert(c->readRegister(c,"cpsr",&cpsr));uint16_t ime=c->busRead16(c,0x04000208);c->busWrite16(c,0x04000208,0);
   assert(c->writeRegister(c,"cpsr",address&1u?0xFF:0xDF));assert(c->writeRegister(c,"sp",0x03007C00));
   assert(c->writeRegister(c,"r0",key));assert(c->writeRegister(c,"lr",0x03007E01));assert(c->writeRegister(c,"pc",address&~1u));
   unsigned steps=0;do{c->step(c);assert(c->readRegister(c,"pc",&pc));assert(++steps<10000000);}while((uint32_t)pc!=0x03007E02);
   assert(c->readRegister(c,"r0",&retval));assert(c->writeRegister(c,"cpsr",cpsr));
   for(unsigned i=0;i<15;++i){snprintf(reg,sizeof(reg),"r%u",i);assert(c->writeRegister(c,reg,saved[i]));}
   assert(c->writeRegister(c,"pc",saved[15]-(cpsr&32?2:4)));c->busWrite16(c,0x04000208,ime);printf("%08x\n",retval);
  }
  else if(!strcmp(command,"quit"))break;
 }
 c->unloadROM(c);mCoreConfigDeinit(&c->config);c->deinit(c);free(video);return 0;
}
