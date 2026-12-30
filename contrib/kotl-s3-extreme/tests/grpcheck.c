/* Run only in an isolated Win3.1 test copy: exits Windows on completion.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static UINT tick,ready_tick;
static int warning,done,names;
static FILE *logfile;
static HWND app,progman;
static FARPROC enum_proc,child_proc;
static char wanted[64][120];
static BYTE seen[64];
static BOOL CALLBACK EnumProc(HWND h,LPARAM p)
{
 char title[160];(void)p;
 GetWindowText(h,title,sizeof(title));
 if(!strcmp(title,"Program Manager"))progman=h;
 if(!strcmp(title,"Extremely Low on Memory")||!strcmp(title,"Program Group Error")) {
  fprintf(logfile,"WARNING: %s\n",title);warning=1;PostMessage(h,WM_COMMAND,IDOK,0);
 }
 return TRUE;
}
static BOOL CALLBACK ChildProc(HWND h,LPARAM p)
{
 char title[160];int i;(void)p;GetWindowText(h,title,sizeof(title));
 for(i=0;i<names;i++)if(!strcmp(title,wanted[i]))seen[i]=1;
 return TRUE;
}
static int check_groups(void)
{
 int i;memset(seen,0,sizeof(seen));
 EnumWindows((WNDENUMPROC)enum_proc,0);
 if(!progman)return 0;
 EnumChildWindows(progman,(WNDENUMPROC)child_proc,0);
 for(i=0;i<names;i++)if(!seen[i])return 0;
 return names>0;
}
static void finish(int ok)
{
 int i;if(done)return;done=1;KillTimer(app,1);
 for(i=0;i<names;i++)fprintf(logfile,"group loaded=%d %s\n",seen[i],wanted[i]);
 fprintf(logfile,"groups verified=%d conversion warning=%d\n%s\n",names,warning,ok&&!warning?"PASS":"FAIL");fclose(logfile);
 ExitWindows(0,0);PostQuitMessage(0);
}
static LONG FAR PASCAL WndProc(HWND h,UINT m,WPARAM w,LPARAM l)
{
 if(m==WM_TIMER) {
  tick++;
  if(!ready_tick&&check_groups())ready_tick=tick;
  else if(ready_tick&&tick>=ready_tick+4)finish(check_groups());
  if(tick>60)finish(0);
  return 0;
 }
 return DefWindowProc(h,m,w,l);
}
int PASCAL WinMain(HINSTANCE hi,HINSTANCE hp,LPSTR cmd,int show)
{
 WNDCLASS wc;MSG msg;FARPROC wp;HDC dc;FILE *cfg;char line[160];
 (void)hp;(void)cmd;(void)show;
 logfile=fopen("C:\\GRPCHECK.TXT","w");if(!logfile)return 1;
 cfg=fopen("C:\\GRPCHECK.CFG","r");if(!cfg)return 2;
 while(names<64&&fgets(line,sizeof(line),cfg)) {
  char *sep=strrchr(line,'|');if(!sep)continue;*sep=0;strcpy(wanted[names++],line);
 }
 fclose(cfg);
 dc=GetDC(0);fprintf(logfile,"Program Manager conversion test: %dx%dx%d\n",GetDeviceCaps(dc,HORZRES),GetDeviceCaps(dc,VERTRES),GetDeviceCaps(dc,BITSPIXEL));ReleaseDC(0,dc);
 wp=MakeProcInstance((FARPROC)WndProc,hi);enum_proc=MakeProcInstance((FARPROC)EnumProc,hi);child_proc=MakeProcInstance((FARPROC)ChildProc,hi);
 memset(&wc,0,sizeof(wc));wc.lpfnWndProc=(WNDPROC)wp;wc.hInstance=hi;wc.lpszClassName="KGRPCHECK";RegisterClass(&wc);
 app=CreateWindow("KGRPCHECK","Kotl group test",0,0,0,0,0,0,0,hi,0);
 SetTimer(app,1,500,0);fprintf(logfile,"Progman WinExec=%u\n",WinExec("PROGMAN.EXE",SW_SHOWNORMAL));
 while(GetMessage(&msg,0,0,0)){TranslateMessage(&msg);DispatchMessage(&msg);}
 return 0;
}
