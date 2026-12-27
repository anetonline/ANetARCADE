#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#define ID_PATH 101
#define ID_INSTALL 102
#define ID_BBS 103
#define ID_DOMAIN 104
#define ID_SHARE 105
#define ID_CHAT 106
#define RES_BASE 2000
static HWND pathbox,statusbox,bbsbox,domainbox,sharebox,chatbox;
static HINSTANCE app;
#include "payload.h"          /* paths[], preserve[]: made from payload-files.txt by util/make_release.sh */
static int ensure_dir(const char *path){char buf[MAX_PATH];size_t i,n=strlen(path);if(n>=MAX_PATH)return 0;strcpy(buf,path);for(i=3;i<n;i++){if(buf[i]=='\\'||buf[i]=='/'){char c=buf[i];buf[i]=0;if(!CreateDirectoryA(buf,NULL)&&GetLastError()!=ERROR_ALREADY_EXISTS)return 0;buf[i]=c;}}return CreateDirectoryA(buf,NULL)||GetLastError()==ERROR_ALREADY_EXISTS;}
static int identical_file(const char *path,const void *data,DWORD length){
 HANDLE f;
 DWORD size,high=0,read=0,offset=0;
 unsigned char buf[4096];
 const unsigned char *expected=(const unsigned char *)data;
 int equal=1;

 f=CreateFileA(path,GENERIC_READ,FILE_SHARE_READ,NULL,
               OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
 if(f==INVALID_HANDLE_VALUE)return 0;

 size=GetFileSize(f,&high);
 if(size==INVALID_FILE_SIZE&&GetLastError()!=NO_ERROR){
  CloseHandle(f);
  return 0;
 }
 if(high||size!=length){
  CloseHandle(f);
  return 0;
 }

 while(offset<length){
  DWORD want=length-offset;
  if(want>sizeof(buf))want=sizeof(buf);
  if(!ReadFile(f,buf,want,&read,NULL)||read!=want||
     memcmp(buf,expected+offset,want)!=0){
   equal=0;
   break;
  }
  offset+=want;
 }
 CloseHandle(f);
 return equal;
}

static int install_file(const char *root,int index,char *err,size_t errlen){
 char target[MAX_PATH],temp[MAX_PATH];HRSRC res;HGLOBAL data;DWORD length,done;HANDLE f;const void *bytes;DWORD e;
 {
  int n=_snprintf(target,sizeof target,"%s\\%s",root,paths[index]);
  if(n<0||n>=(int)sizeof target){
   _snprintf(err,errlen,"Installation path too long for %s",paths[index]);
   return 0;
  }
 }
 if(preserve[index]&&GetFileAttributesA(target)!=INVALID_FILE_ATTRIBUTES)return 1;
 if(!ensure_dir(root)){_snprintf(err,errlen,"Cannot create installation directory (error %lu)",(unsigned long)GetLastError());return 0;}
 {char parent[MAX_PATH];char *slash;strcpy(parent,target);slash=strrchr(parent,'\\');if(slash){*slash=0;if(!ensure_dir(parent)){_snprintf(err,errlen,"Cannot create directory for %s (error %lu)",paths[index],(unsigned long)GetLastError());return 0;}}}
 res=FindResourceA(app,MAKEINTRESOURCEA(RES_BASE+index),RT_RCDATA);
 if(!res){_snprintf(err,errlen,"Embedded file missing: %s",paths[index]);return 0;}
 length=SizeofResource(app,res);data=LoadResource(app,res);bytes=data?LockResource(data):NULL;
 if(!bytes){_snprintf(err,errlen,"Cannot read embedded file: %s",paths[index]);return 0;}
 /* Unchanged embedded files need neither replacement nor backup. */
 if(identical_file(target,bytes,length))return 1;
 {
  char parent[MAX_PATH],*slash;
  strcpy(parent,target);
  slash=strrchr(parent,'\\');
  if(!slash){
   _snprintf(err,errlen,"Invalid installation path");
   return 0;
  }
  *slash=0;
  if(!GetTempFileNameA(parent,"PKO",0,temp)){
   _snprintf(err,errlen,"Cannot create temporary file (error %lu)",
             (unsigned long)GetLastError());
   return 0;
  }
 }
 f=CreateFileA(temp,GENERIC_WRITE,0,NULL,TRUNCATE_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
 if(f==INVALID_HANDLE_VALUE){
  e=GetLastError();
  DeleteFileA(temp);
  _snprintf(err,errlen,"Cannot open temporary file (error %lu)",(unsigned long)e);
  return 0;
 }
 if(!WriteFile(f,bytes,length,&done,NULL)||done!=length){e=GetLastError();CloseHandle(f);DeleteFileA(temp);_snprintf(err,errlen,"Cannot write %s (error %lu)",paths[index],(unsigned long)e);return 0;}
 if(!CloseHandle(f)){e=GetLastError();DeleteFileA(temp);_snprintf(err,errlen,"Cannot close %s (error %lu)",paths[index],(unsigned long)e);return 0;}
 if(!preserve[index]&&GetFileAttributesA(target)!=INVALID_FILE_ATTRIBUTES){
  char backup[MAX_PATH];
  unsigned int attempt;
  int backed_up=0;

  for(attempt=0;attempt<1000;attempt++){
   int n;
   if(attempt==0)
    n=_snprintf(backup,sizeof backup,"%s.previous",target);
   else
    n=_snprintf(backup,sizeof backup,"%s.previous.%03u",target,attempt);

   if(n<0||n>=(int)sizeof backup){
    DeleteFileA(temp);
    _snprintf(err,errlen,"Backup path too long for %s",paths[index]);
    return 0;
   }

   if(CopyFileA(target,backup,TRUE)){
    backed_up=1;
    break;
   }

   e=GetLastError();
   if(e!=ERROR_FILE_EXISTS&&e!=ERROR_ALREADY_EXISTS){
    DeleteFileA(temp);
    _snprintf(err,errlen,"Cannot back up %s (error %lu)",paths[index],(unsigned long)e);
    return 0;
   }
  }

  if(!backed_up){
   DeleteFileA(temp);
   _snprintf(err,errlen,"Too many existing backups for %s",paths[index]);
   return 0;
  }
 }
 if(!MoveFileExA(temp,target,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){e=GetLastError();DeleteFileA(temp);_snprintf(err,errlen,"Cannot install %s (error %lu). Close running game first.",paths[index],(unsigned long)e);return 0;}
 return 1;
}

static void install(void){char root[MAX_PATH],err[512]={0},path[MAX_PATH],cmd[2048];int i;STARTUPINFOA si={0};PROCESS_INFORMATION pi={0};DWORD code=1;
 GetWindowTextA(pathbox,root,sizeof root);if(!root[0])return;
 SetWindowTextA(statusbox,"Installing program and documentation...");
 for(i=0;i<(int)(sizeof paths/sizeof paths[0]);i++)if(!install_file(root,i,err,sizeof err)){MessageBoxA(0,err,"ANetARCADE Setup",MB_ICONERROR);return;}
 _snprintf(cmd,sizeof cmd,"\"%s\\anetarcade.exe\" --arcade-config",root);
 si.cb=sizeof si;SetWindowTextA(statusbox,"Complete configuration in the setup console...");
 if(!CreateProcessA(NULL,cmd,NULL,NULL,FALSE,0,NULL,root,&si,&pi)){MessageBoxA(0,"Cannot start configuration utility.","ANetARCADE Setup",MB_ICONERROR);return;}
 WaitForSingleObject(pi.hProcess,INFINITE);GetExitCodeProcess(pi.hProcess,&code);CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
 SetWindowTextA(statusbox,code?"Setup incomplete. Run anetarcade.exe --chat-config to retry.":"Installed and configured. Add the door to your BBS menu.");
 MessageBoxA(0,code?"Chat setup failed; existing profiles and scores are retained.":"ANetARCADE installation complete.","ANetARCADE Setup",code?MB_ICONERROR:MB_ICONINFORMATION);
}
static LRESULT CALLBACK wndproc(HWND h,UINT m,WPARAM w,LPARAM l){(void)l;switch(m){case WM_CREATE:
 CreateWindowA("STATIC","ANetARCADE " APP_VERSION " Setup",WS_CHILD|WS_VISIBLE,20,15,470,24,h,0,app,0);
 CreateWindowA("STATIC","Installation directory:",WS_CHILD|WS_VISIBLE,20,50,470,20,h,0,app,0);
 pathbox=CreateWindowExA(WS_EX_CLIENTEDGE,"EDIT","C:\\sbbs\\xtrn\\ANetARCADE",WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL,20,75,460,25,h,(HMENU)ID_PATH,app,0);
 CreateWindowA("STATIC","Setup asks about InterBBS scores and shared live chat.\r\nUpgrades preserve existing game and chat settings.",WS_CHILD|WS_VISIBLE,20,115,470,45,h,0,app,0);
 CreateWindowA("BUTTON","Install / Configure",WS_CHILD|WS_VISIBLE,20,175,220,33,h,(HMENU)ID_INSTALL,app,0);
 statusbox=CreateWindowA("STATIC","Stop active door sessions before upgrading.",WS_CHILD|WS_VISIBLE,20,225,470,45,h,0,app,0);
 return 0;case WM_COMMAND:if(LOWORD(w)==ID_INSTALL)install();return 0;case WM_DESTROY:PostQuitMessage(0);return 0;}return DefWindowProcA(h,m,w,l);}
static int unattended_update(const char *root){
 const int total=sizeof paths/sizeof paths[0];char backup[MAX_PATH],target[MAX_PATH],saved[MAX_PATH],err[512];int existed[32]={0},i,j;DWORD attr;
 if(strlen(root)>MAX_PATH-100||total>32)return 1;
 snprintf(target,sizeof target,"%s\\anetarcade.cfg",root);if(GetFileAttributesA(target)==INVALID_FILE_ATTRIBUTES)return 1;
 snprintf(target,sizeof target,"%s\\.anetarcade-maintenance",root);if(GetFileAttributesA(target)==INVALID_FILE_ATTRIBUTES)return 1;
 for(i=0;i<2;i++){snprintf(target,sizeof target,"%s\\%s",root,i?"hub":"docs");attr=GetFileAttributesA(target);if(attr!=INVALID_FILE_ATTRIBUTES&&(attr&FILE_ATTRIBUTE_REPARSE_POINT))return 1;}
 snprintf(backup,sizeof backup,"%s\\update-backup-%lu-%lu",root,(unsigned long)GetTickCount(),(unsigned long)GetCurrentProcessId());
 if(!CreateDirectoryA(backup,NULL))return 1;
 for(i=0;i<total;i++){
  snprintf(target,sizeof target,"%s\\%s",root,paths[i]);attr=GetFileAttributesA(target);
  if(attr!=INVALID_FILE_ATTRIBUTES){
   if(attr&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))return 1;
   snprintf(saved,sizeof saved,"%s\\file-%02d",backup,i);if(!CopyFileA(target,saved,TRUE))return 1;existed[i]=1;
  }
 }
 for(i=0;i<total;i++)if(!install_file(root,i,err,sizeof err)){
  int restored=1;for(j=0;j<=i;j++){
   snprintf(target,sizeof target,"%s\\%s",root,paths[j]);
   if(preserve[j])continue;
   if(existed[j]){snprintf(saved,sizeof saved,"%s\\file-%02d",backup,j);if(!CopyFileA(saved,target,FALSE))restored=0;}else if(GetFileAttributesA(target)!=INVALID_FILE_ATTRIBUTES&&!DeleteFileA(target))restored=0;
  }
  MessageBoxA(NULL,restored?err:"Update failed and rollback was incomplete. Restore files from update-backup before reopening the game.","ANetARCADE update failed",MB_ICONERROR);return 1;
 }
 return 0;
}

int WINAPI WinMain(HINSTANCE h,HINSTANCE prev,LPSTR cmd,int show){WNDCLASSA wc={0};MSG msg;HWND win;(void)prev;app=h;
 if(!strncmp(cmd,"--update ",9)){char root[MAX_PATH];const char*p=cmd+9;size_t n=strlen(p);if(n>=2&&p[0]=='"'&&p[n-1]=='"'){p++;n-=2;}if(!n||n>=sizeof root)return 1;memcpy(root,p,n);root[n]=0;return unattended_update(root);}wc.lpfnWndProc=wndproc;wc.hInstance=h;wc.lpszClassName="ANetArcadeSetup";wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);wc.hCursor=LoadCursor(NULL,IDC_ARROW);RegisterClassA(&wc);win=CreateWindowA(wc.lpszClassName,"ANetARCADE - Setup",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,520,330,NULL,NULL,h,NULL);ShowWindow(win,show);while(GetMessageA(&msg,NULL,0,0)>0){TranslateMessage(&msg);DispatchMessageA(&msg);}return 0;}
