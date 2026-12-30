/* Native-resolution and fullscreen visual check. GPL-3.0-or-later. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
static HINSTANCE instance;
static void block(HDC dc,int x,int y,int w,int h,COLORREF c)
{RECT r;HBRUSH b=CreateSolidBrush(c);SetRect(&r,x,y,x+w,y+h);FillRect(dc,&r,b);DeleteObject(b);}
static LONG FAR PASCAL Proc(HWND h,UINT m,WPARAM w,LPARAM l)
{
 if(m==WM_PAINT) {
  PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);RECT r;HFONT f,old;char info[128];FILE *out;int i,width,height;
  GetClientRect(h,&r);width=r.right;height=r.bottom;
  block(dc,0,0,width,height,RGB(16,28,44));
  block(dc,0,0,width,12,RGB(255,0,0));block(dc,0,height-12,width,12,RGB(0,100,255));
  block(dc,0,12,12,height-24,RGB(0,255,0));block(dc,width-12,12,12,height-24,RGB(255,255,0));
  f=CreateFont(38,0,0,0,FW_BOLD,0,0,0,ANSI_CHARSET,OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,VARIABLE_PITCH,"Arial");
  old=SelectObject(dc,f);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(255,255,255));
  wsprintf(info,"Kotl S3 Extreme: %d x %d, %d-bit",GetDeviceCaps(dc,HORZRES),GetDeviceCaps(dc,VERTRES),GetDeviceCaps(dc,BITSPIXEL));
  TextOut(dc,48,48,info,lstrlen(info));
  SelectObject(dc,old);DeleteObject(f);
  TextOut(dc,48,110,"All four coloured borders must reach the screen edges in fullscreen.",67);
  TextOut(dc,48,140,"Fine vertical lines below are one guest pixel wide.",50);
  for(i=0;i<512;i++)block(dc,48+i,190,1,160,(i&1)?RGB(255,255,255):RGB(0,0,0));
  block(dc,width-112,48,64,64,RGB(255,255,255));block(dc,48,height-112,64,64,RGB(255,255,255));
  block(dc,width-112,height-112,64,64,RGB(255,255,255));
  out=fopen("C:\\DISPLAY.TXT","w");fprintf(out,"guest=%dx%dx%d client=%dx%d\n",GetDeviceCaps(dc,HORZRES),GetDeviceCaps(dc,VERTRES),GetDeviceCaps(dc,BITSPIXEL),width,height);fclose(out);
  EndPaint(h,&ps);return 0;
 }
 if(m==WM_DESTROY){PostQuitMessage(0);return 0;}
 return DefWindowProc(h,m,w,l);
}
int PASCAL WinMain(HINSTANCE hi,HINSTANCE hp,LPSTR cmd,int show)
{
 WNDCLASS wc;MSG msg;HWND win;(void)hp;(void)cmd;(void)show;instance=hi;
 _fmemset(&wc,0,sizeof(wc));wc.lpfnWndProc=(WNDPROC)MakeProcInstance((FARPROC)Proc,hi);wc.hInstance=hi;
 wc.lpszClassName="KDISPCHECK";wc.hCursor=LoadCursor(0,IDC_ARROW);RegisterClass(&wc);
 win=CreateWindow("KDISPCHECK","Kotl Rendering Check",WS_POPUP|WS_VISIBLE,0,0,GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN),0,0,hi,0);
 UpdateWindow(win);while(GetMessage(&msg,0,0,0)){TranslateMessage(&msg);DispatchMessage(&msg);}return 0;
}
