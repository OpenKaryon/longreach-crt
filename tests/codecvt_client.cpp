// SPDX-License-Identifier: MIT
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/utime.h>
#include <io.h>
#include <locale>
#include <codecvt>
#include <fstream>
#include <cstdio>
#include <cstring>
#include <clocale>
#include <cwchar>
#include <longreach/h5.h>
#include <longreach/gnu_abi.h>
extern "C" const char *__cdecl lr_set_ctype(const char *);
#include <longreach/gnu_lconv.h>
#include <longreach/stream.h>
static int one(const char*name,wchar_t unit,const unsigned char*expected,size_t size,bool distinct){
 if(!std::setlocale(LC_ALL,"C"))return 1;
 _locale_t other=_create_locale(LC_ALL,"C");
 const char *ambient=std::strstr(name,"932")?"ru-RU.1251":"ja-JP.932";
 if(!other||!lr_set_ctype(ambient))return 2;
 if(!std::setlocale(LC_CTYPE,name)){
   _free_locale(other);
   std::printf("SKIP native Japanese LC_CTYPE unavailable\n");
   return std::strstr(name,"932")?0:3;
 }
 std::locale loc(name);
 const char *native=distinct?"C":name;
 if(!std::setlocale(LC_CTYPE,native))return 11;
 auto &cv=std::use_facet<std::codecvt<wchar_t,char,mbstate_t>>(loc);
 wchar_t input[]={unit,unit};
 char output[16]={};
 const wchar_t*next=0;char*last=0;mbstate_t state={};
 auto rc=cv.out(state,input,input+2,next,output,output+sizeof(output),last);
 if(rc!=std::codecvt_base::ok||next!=input+2||size_t(last-output)!=2*size||
 std::memcmp(output,expected,size)||std::memcmp(output+size,expected,size))return 4;
 if(std::strcmp(std::setlocale(LC_CTYPE,0),native)||
    !_iswctype_l(L'A',1,other)||_iswctype_l(L'a',1,other))return 12;
 {
  std::wofstream file("codecvt.dat",std::ios::binary|std::ios::trunc);
  file.imbue(loc);file.write(input,2);file.close();
  if(!file)return 5;
 }
 FILE*f=std::fopen("codecvt.dat","rb");
 char bytes[16]={};if(!f)return 6;
 size_t count=std::fread(bytes,1,sizeof(bytes),f);
 if(std::fclose(f)||count!=2*size||std::memcmp(bytes,expected,size)||
 std::memcmp(bytes+size,expected,size))return 7;
 if(!std::setlocale(LC_CTYPE,0)||std::strcmp(std::setlocale(LC_CTYPE,0),native))return 8;
 if(!lr_set_ctype(0)||std::strcmp(lr_set_ctype(0),ambient))return 10;
 _free_locale(other);
 if(std::remove("codecvt.dat"))return 9;
 std::printf("PASS codecvt and wofstream %s native=%s\n",name,native);return 0;
}
int main(){
 unsigned char ru[]={0xc0},jp[]={0x93,0xfa};
 int rc=0;
 for(int distinct=0;distinct<2 && !rc;++distinct){
  rc=one("Russian_Russia.1251",0x0410,ru,1,distinct!=0);
  if(!rc)rc=one("Japanese_Japan.932",0x65e5,jp,2,distinct!=0);
 }
 std::setlocale(LC_ALL,"C");
 lr_set_ctype("C");
 lr_thread_shutdown();lr_stdio_shutdown();lr_locale_shutdown();
 std::printf("codecvt status=%d\n",rc);return rc;
}
