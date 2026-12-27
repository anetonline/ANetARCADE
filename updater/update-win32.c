#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0601
#include <windows.h>
#include <winhttp.h>
#include <wincrypt.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "public-key.h"
#include "../shared-chat/sha256.h"
#ifndef UPDATE_PLATFORM
#define UPDATE_PLATFORM "windows-x86"
#endif
#define BASE "https://scores.a-net.online/updates"
/* Only HTTPS, standard certificate validation, TLS 1.2, no redirects. */
static int fetch(const char *url,const char *path,unsigned limit){
 wchar_t wide[2048],host[256],route[1536];URL_COMPONENTSW u={0};HINTERNET s=0,c=0,r=0;FILE*f=0;int ok=0;DWORD code=0,n=sizeof code,got=0,total=0;char buf[32768];
 if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,url,-1,wide,2048))return 0;
 u.dwStructSize=sizeof u;u.lpszHostName=host;u.dwHostNameLength=255;u.lpszUrlPath=route;u.dwUrlPathLength=1535;
 if(!WinHttpCrackUrl(wide,0,0,&u)||u.nScheme!=INTERNET_SCHEME_HTTPS||u.dwExtraInfoLength)return 0;host[u.dwHostNameLength]=0;route[u.dwUrlPathLength]=0;
 s=WinHttpOpen(L"A-Net Game Updater/1.0",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0);if(!s)goto done;
 {DWORD tls=WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2;if(!WinHttpSetOption(s,WINHTTP_OPTION_SECURE_PROTOCOLS,&tls,sizeof tls))goto done;}
 WinHttpSetTimeouts(s,8000,8000,15000,30000);c=WinHttpConnect(s,host,u.nPort,0);if(!c)goto done;
 r=WinHttpOpenRequest(c,L"GET",route,NULL,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE);if(!r)goto done;
 {DWORD flags=WINHTTP_DISABLE_REDIRECTS;if(!WinHttpSetOption(r,WINHTTP_OPTION_DISABLE_FEATURE,&flags,sizeof flags))goto done;}
 if(!WinHttpSendRequest(r,WINHTTP_NO_ADDITIONAL_HEADERS,0,WINHTTP_NO_REQUEST_DATA,0,0,0)||!WinHttpReceiveResponse(r,NULL)||!WinHttpQueryHeaders(r,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,NULL,&code,&n,NULL)||code!=200)goto done;
 f=fopen(path,"wb");if(!f)goto done;
 do{if(!WinHttpReadData(r,buf,sizeof buf,&got))goto done;if(got>limit-total)goto done;if(got&&fwrite(buf,1,got,f)!=got)goto done;total+=got;}while(got);
 if(fclose(f)){f=0;goto done;}f=0;ok=1;
 done:if(f)fclose(f);if(r)WinHttpCloseHandle(r);if(c)WinHttpCloseHandle(c);if(s)WinHttpCloseHandle(s);if(!ok){printf("Download failed (HTTP %lu, Windows %lu).\n",(unsigned long)code,(unsigned long)GetLastError());DeleteFileA(path);}return ok;
}
static size_t readfile(const char*p,unsigned char*b,size_t cap){FILE*f=fopen(p,"rb");size_t n;if(!f)return 0;n=fread(b,1,cap,f);if(ferror(f)||!feof(f)){fclose(f);return 0;}fclose(f);return n;}
static int verify(const BYTE*body,DWORD len,BYTE*sig,DWORD siglen){
 HCRYPTPROV prov=0;HCRYPTKEY key=0;HCRYPTHASH hash=0;CERT_PUBLIC_KEY_INFO *info=0;DWORD size=0,i;int ok=0;
 if(siglen!=384)return 0;
 if(!CryptAcquireContextA(&prov,NULL,NULL,PROV_RSA_AES,CRYPT_VERIFYCONTEXT))goto done;
 if(!CryptDecodeObjectEx(X509_ASN_ENCODING,X509_PUBLIC_KEY_INFO,update_public_der,sizeof update_public_der,CRYPT_DECODE_ALLOC_FLAG,NULL,&info,&size))goto done;
 if(!CryptImportPublicKeyInfo(prov,X509_ASN_ENCODING,info,&key)||!CryptCreateHash(prov,CALG_SHA_256,0,0,&hash)||!CryptHashData(hash,body,len,0))goto done;
 /* CryptoAPI uses little-endian RSA signatures; OpenSSL writes big-endian. */
 for(i=0;i<siglen/2;i++){BYTE t=sig[i];sig[i]=sig[siglen-i-1];sig[siglen-i-1]=t;}
 ok=CryptVerifySignatureA(hash,sig,siglen,key,NULL,0);
 done:if(info)LocalFree(info);if(hash)CryptDestroyHash(hash);if(key)CryptDestroyKey(key);if(prov)CryptReleaseContext(prov,0);return ok;
}
static int running(void){HANDLE s=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);PROCESSENTRY32 p={0};if(s==INVALID_HANDLE_VALUE)return 1;p.dwSize=sizeof p;if(!Process32First(s,&p)){CloseHandle(s);return 1;}do{if(!_stricmp(p.szExeFile,"anetarcade.exe")){CloseHandle(s);return 1;}}while(Process32Next(s,&p));CloseHandle(s);return 0;}
static int version(const char*s,unsigned*v){int n=0;return sscanf(s,"%u.%u.%u%n",v,v+1,v+2,&n)==3&&n==(int)strlen(s)&&v[0]<10000&&v[1]<10000&&v[2]<10000;}
static int newer(const char*a,const char*b){unsigned x[3],y[3];int i;if(!version(a,x)||!version(b,y))return 0;for(i=0;i<3;i++){if(x[i]>y[i])return 1;if(x[i]<y[i])return 0;}return 0;}
int main(int argc,char**argv){
 char root[MAX_PATH],temp[MAX_PATH],dir[MAX_PATH],mp[MAX_PATH],sp[MAX_PATH],exe[MAX_PATH],gate[MAX_PATH],url[2048],current[64]=APP_VERSION,fields[7][2048]={{0}},answer[16],cmd[2048];
 unsigned char manifest[8193],sig[513],chunk[32768],digest[32];const char*names[]={"game","platform","version","url","size","sha256","notes"};unsigned seen=0;size_t len,slen,n;char *line,*next;unsigned long size;FILE*f;int result=1,locked=0,i;HANDLE marker;SHA sha;char hash[65];
 DWORD count=GetModuleFileNameA(NULL,root,sizeof root);if(!count||count>=sizeof root)return 1;char*slash=strrchr(root,'\\');if(!slash)return 1;*slash=0;SetCurrentDirectoryA(root);
 f=fopen("release.version","r");if(f){if(!fgets(current,sizeof current,f)){fclose(f);return 1;}fclose(f);current[strcspn(current,"\r\n")]=0;}
 if(strlen(root)>MAX_PATH-40)return 1;
 snprintf(gate,sizeof gate,"%s\\.anetarcade-maintenance",root);
 if(!GetTempPathA(sizeof temp,temp)||!GetTempFileNameA(temp,"anu",0,dir))return 1;DeleteFileA(dir);if(!CreateDirectoryA(dir,NULL))return 1;
 snprintf(mp,sizeof mp,"%s\\release.txt",dir);snprintf(sp,sizeof sp,"%s\\release.sig",dir);snprintf(exe,sizeof exe,"%s\\update.exe",dir);
 snprintf(url,sizeof url,BASE "/anetarcade/%s.txt",UPDATE_PLATFORM);printf("ANetARCADE %s - checking %s updates...\n",current,UPDATE_PLATFORM);
 if(!fetch(url,mp,8192))goto done;snprintf(url,sizeof url,BASE "/anetarcade/%s.sig",UPDATE_PLATFORM);if(!fetch(url,sp,512))goto done;
 len=readfile(mp,manifest,8192);slen=readfile(sp,sig,512);if(!len||!verify(manifest,(DWORD)len,sig,(DWORD)slen)){puts("Release signature rejected. Nothing installed.");goto done;}manifest[len]=0;
 line=(char*)manifest;while(*line){next=strchr(line,'\n');if(!next)goto done;*next=0;char*eq=strchr(line,'=');if(!eq)goto done;*eq++=0;for(i=0;i<7;i++)if(!strcmp(line,names[i]))break;if(i==7||(seen&(1u<<i))||strlen(eq)>=sizeof fields[i])goto done;strcpy(fields[i],eq);seen|=1u<<i;line=next+1;}
 if(seen!=127||strcmp(fields[0],"anetarcade")||strcmp(fields[1],UPDATE_PLATFORM)||strlen(fields[5])!=64||strncmp(fields[3],BASE "/packages/",strlen(BASE "/packages/")))goto done;
 for(char*p=fields[3]+strlen(BASE "/packages/");*p;p++)if(!((*p>='a'&&*p<='z')||(*p>='A'&&*p<='Z')||(*p>='0'&&*p<='9')||strchr("._-",*p)))goto done;
 {char*end;size=strtoul(fields[4],&end,10);if(*end||!size||size>104857600)goto done;}
 if(!newer(fields[2],current)){puts("Up to date.");result=0;goto done;}
 printf("Available: %s\n%s\n",fields[2],fields[6]);if(argc==2&&!strcmp(argv[1],"--check")){result=0;goto done;}
 printf("Download and install this update? Y/N [N]: ");if(!fgets(answer,sizeof answer,stdin)||(*answer!='Y'&&*answer!='y')){puts("Cancelled.");result=0;goto done;}
 if(!fetch(fields[3],exe,(unsigned)size))goto done;f=fopen(exe,"rb");if(!f)goto done;sha_init(&sha);slen=0;while((n=fread(chunk,1,sizeof chunk,f))){sha_add(&sha,chunk,n);slen+=n;}i=ferror(f);fclose(f);sha_end(&sha,digest);hex_digest(digest,hash);if(i||slen!=size||strcmp(hash,fields[5])){puts("Download hash / size mismatch.");goto done;}
 marker=CreateFileA(gate,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);if(marker==INVALID_HANDLE_VALUE){puts("Another update or maintenance operation is active.");goto done;}CloseHandle(marker);locked=1;
 if(running()){puts("An A-Net Arcade session is active. Nothing replaced; retry when callers finish.");goto done;}
 {STARTUPINFOA si={0};PROCESS_INFORMATION pi={0};DWORD code=1;si.cb=sizeof si;snprintf(cmd,sizeof cmd,"\"%s\" --update \"%s\"",exe,root);if(!CreateProcessA(NULL,cmd,NULL,NULL,FALSE,0,NULL,root,&si,&pi))goto done;WaitForSingleObject(pi.hProcess,INFINITE);GetExitCodeProcess(pi.hProcess,&code);CloseHandle(pi.hThread);CloseHandle(pi.hProcess);if(code){puts("Installer failed; see its error message.");goto done;}}
 printf("Update to %s complete.\n",fields[2]);result=0;
 done:if(locked)DeleteFileA(gate);DeleteFileA(exe);DeleteFileA(mp);DeleteFileA(sp);RemoveDirectoryA(dir);if(result)puts("Update not installed.");if(!(argc==2&&!strcmp(argv[1],"--check"))){puts("Press Enter to close.");fgets(answer,sizeof answer,stdin);}return result;
}
