#ifndef PUMPKO_NATIVE_NET_H
#define PUMPKO_NATIVE_NET_H
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winhttp.h>
#include <wincrypt.h>
#include <stdio.h>
#include <wchar.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
static int pn_json_get(const char *s,const char *key,char *out,size_t cap){
 char pattern[128];const char *p;size_t n=0;snprintf(pattern,sizeof(pattern),"\"%s\"",key);
 p=strstr(s,pattern);if(!p)return 0;p+=strlen(pattern);while(*p&&isspace((unsigned char)*p))p++;if(*p++!=':')return 0;
 while(*p&&isspace((unsigned char)*p))p++;if(*p=='\"'){p++;while(*p&&*p!='\"'){if(*p=='\\'){p++;if(!*p)return 0;}if(n+1>=cap)return 0;out[n++]=*p++;}if(*p!='\"')return 0;}
 else {while(*p&&!strchr(",}\r\n \t",*p)){if(n+1>=cap)return 0;out[n++]=*p++;}}
 out[n]=0;return 1;
}
static int pn_read(const char *path,char *buf,size_t cap){FILE*f=fopen(path,"rb");size_t n;if(!f)return 0;n=fread(buf,1,cap-1,f);if(ferror(f)||!feof(f)){fclose(f);return 0;}buf[n]=0;fclose(f);return 1;}
static int pn_atomic(const char *path,const char *text){char tmp[MAX_PATH];FILE*f;size_t n=strlen(text);if(strlen(path)+5>=sizeof(tmp))return 0;snprintf(tmp,sizeof(tmp),"%s.tmp",path);f=fopen(tmp,"wb");if(!f)return 0;if(fwrite(text,1,n,f)!=n||fflush(f)){fclose(f);DeleteFileA(tmp);return 0;}fclose(f);if(!MoveFileExA(tmp,path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){DeleteFileA(tmp);return 0;}return 1;}
static int pn_hash(const BYTE*data,DWORD len,const BYTE*key,DWORD keylen,char hex[65]){
 HCRYPTPROV prov=0;HCRYPTHASH hash=0;HCRYPTKEY hkey=0;BYTE digest[32];DWORD sz=32;int ok=0,i;
 if(!CryptAcquireContextA(&prov,NULL,NULL,PROV_RSA_AES,CRYPT_VERIFYCONTEXT))goto done;
 if(key){struct {BLOBHEADER hdr;DWORD size;BYTE bytes[128];} blob;HMAC_INFO info;
 if(keylen>128)goto done;memset(&blob,0,sizeof(blob));blob.hdr.bType=PLAINTEXTKEYBLOB;blob.hdr.bVersion=CUR_BLOB_VERSION;blob.hdr.aiKeyAlg=CALG_RC2;blob.size=keylen;memcpy(blob.bytes,key,keylen);
 if(!CryptImportKey(prov,(BYTE*)&blob,sizeof(BLOBHEADER)+sizeof(DWORD)+keylen,0,CRYPT_IPSEC_HMAC_KEY,&hkey))goto done;
 if(!CryptCreateHash(prov,CALG_HMAC,hkey,0,&hash))goto done;
 memset(&info,0,sizeof(info));info.HashAlgid=CALG_SHA_256;if(!CryptSetHashParam(hash,HP_HMAC_INFO,(BYTE*)&info,0))goto done;
 }else if(!CryptCreateHash(prov,CALG_SHA_256,0,0,&hash))goto done;
 if(!CryptHashData(hash,data,len,0)||!CryptGetHashParam(hash,HP_HASHVAL,digest,&sz,0)||sz!=32)goto done;
 for(i=0;i<32;i++)sprintf(hex+i*2,"%02x",digest[i]);hex[64]=0;ok=1;
 done:if(hash)CryptDestroyHash(hash);if(hkey)CryptDestroyKey(hkey);if(prov)CryptReleaseContext(prov,0);return ok;
}
static int pn_escape(const char *src,char *dst,size_t cap){size_t n=0;const unsigned char*p=(const unsigned char*)src;for(;*p;p++){if(*p<32||*p==127)return 0;if(*p=='\"'||*p=='\\'){if(n+2>=cap)return 0;dst[n++]='\\';}if(n+1>=cap)return 0;dst[n++]=*p;}dst[n]=0;return 1;}
/* WinHTTP uses the OS TLS stack and validates certificates by default. Never suppress certificate errors. */
static DWORD pn_last_error = 0;
static const char *pn_last_stage = "none";
#define PN_FAIL(stage) do { pn_last_stage = stage; pn_last_error = GetLastError(); goto done; } while(0)

static int pn_request(const char *url,const wchar_t*method,const char *body,const char *signature,char *out,size_t cap,DWORD *status){
 URL_COMPONENTSW u;wchar_t wide[2048],host[256],path[1024],extra[512],fullpath[1536];HINTERNET ses=0,con=0,req=0;DWORD got=0,total=0,avail;int ok=0;wchar_t hdr[256]=L"Content-Type: application/json\r\n";
 pn_last_error=0;pn_last_stage="none";
 if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,url,-1,wide,2048))return 0;
 memset(&u,0,sizeof(u));u.dwStructSize=sizeof(u);u.lpszHostName=host;u.dwHostNameLength=255;u.lpszUrlPath=path;u.dwUrlPathLength=1023;u.lpszExtraInfo=extra;u.dwExtraInfoLength=511;
 if(!WinHttpCrackUrl(wide,0,0,&u))return 0;host[u.dwHostNameLength]=0;path[u.dwUrlPathLength]=0;extra[u.dwExtraInfoLength]=0;if(wcslen(path)+wcslen(extra)+1>=1536)return 0;wcscpy(fullpath,path);wcscat(fullpath,extra);
 if(u.nScheme!=INTERNET_SCHEME_HTTPS)return 0;
 ses=WinHttpOpen(L"A-Net Shared Lobby/1.0",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0);if(!ses)PN_FAIL("WinHttpOpen");
 /* Windows 7 SP1 WinHTTP may not enable TLS 1.2 by default. */
 {DWORD protocols=WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2;
  if(!WinHttpSetOption(ses,WINHTTP_OPTION_SECURE_PROTOCOLS,&protocols,sizeof(protocols)))PN_FAIL("WinHttpSetOption TLS1.2");}
 if(!WinHttpSetTimeouts(ses,2000,2000,2000,2000))PN_FAIL("WinHttpSetTimeouts");
 con=WinHttpConnect(ses,host,u.nPort,0);if(!con)PN_FAIL("WinHttpConnect");
 req=WinHttpOpenRequest(con,method,fullpath,NULL,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE);if(!req)PN_FAIL("WinHttpOpenRequest");
 if(signature){
  wchar_t sig[100];
  int converted;
  if(strlen(signature)!=64)goto done;
  converted=MultiByteToWideChar(CP_ACP,MB_ERR_INVALID_CHARS,signature,-1,sig,100);
  if(!converted)goto done;
  if(wcslen(hdr)+wcslen(L"X-A-Net-Signature: ")+wcslen(sig)+2>=256)goto done;
  wcscat(hdr,L"X-A-Net-Signature: ");
  wcscat(hdr,sig);
  wcscat(hdr,L"\r\n");
 }
 {DWORD redirects=WINHTTP_DISABLE_REDIRECTS;if(!WinHttpSetOption(req,WINHTTP_OPTION_DISABLE_FEATURE,&redirects,sizeof redirects))PN_FAIL("disable redirects");}
 if(!WinHttpSendRequest(req,hdr,(DWORD)wcslen(hdr),(LPVOID)body,body?(DWORD)strlen(body):0,body?(DWORD)strlen(body):0,0))PN_FAIL("WinHttpSendRequest");
 if(!WinHttpReceiveResponse(req,NULL))PN_FAIL("WinHttpReceiveResponse");
 {DWORD size=sizeof(*status);if(!WinHttpQueryHeaders(req,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,NULL,status,&size,NULL))PN_FAIL("WinHttpQueryHeaders");}
 for(;;){
  if(!WinHttpQueryDataAvailable(req,&avail))PN_FAIL("WinHttpQueryDataAvailable");
  if(!avail)break;
  if(avail>=cap-total)goto done;
  got=0;
  if(!WinHttpReadData(req,out+total,avail,&got))PN_FAIL("WinHttpReadData");
  if(got==0)goto done;
  total+=got;
 }
 out[total]=0;ok=1;
 done:if(req)WinHttpCloseHandle(req);if(con)WinHttpCloseHandle(con);if(ses)WinHttpCloseHandle(ses);return ok;
}
#endif
