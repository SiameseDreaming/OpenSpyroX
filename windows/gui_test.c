/* Windows integration test. Drive only the new builder process created here.
 * Arguments: executable, CUE, BIN, empty output parent. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include "dialog.h"
static HWND dialog;
static BOOL CALLBACK locate(HWND hwnd,LPARAM process){
    DWORD id;
    GetWindowThreadProcessId(hwnd,&id);
    if(id==(DWORD)process && GetDlgItem(hwnd,ID_PROGRESS)){
        dialog=hwnd;
        return FALSE;
    }
    return TRUE;
}
int wmain(int argc,wchar_t **argv){
    if(argc!=5)return 10;
    STARTUPINFOW si={.cb=sizeof si,.dwFlags=STARTF_USESHOWWINDOW,.wShowWindow=SW_HIDE};
    PROCESS_INFORMATION pi;
    if(!CreateProcessW(argv[1],NULL,NULL,NULL,FALSE,0,NULL,NULL,&si,&pi))return 11;
    CloseHandle(pi.hThread);
    for(int i=0;i<100 && !dialog;i++){
        Sleep(100);
        EnumWindows(locate,pi.dwProcessId);
    }
    if(!dialog)return 12;
    for(int i=0;i<3;i++)
        SendDlgItemMessageW(dialog,ID_CUE+i,WM_SETTEXT,0,(LPARAM)argv[2+i]);
    SendDlgItemMessageW(dialog,IDOK,BM_CLICK,0,0);
    for(int i=0;i<1800 && !IsWindowEnabled(GetDlgItem(dialog,IDOK));i++)Sleep(100);
    wchar_t status[512]={0};
    SendDlgItemMessageW(dialog,ID_STATUS,WM_GETTEXT,512,(LPARAM)status);
    wprintf(L"%ls\n",status);
    int ok=IsWindowEnabled(GetDlgItem(dialog,ID_OPEN)) &&
           SendDlgItemMessageW(dialog,ID_PROGRESS,PBM_GETPOS,0,0)==100;
    PostMessageW(dialog,WM_CLOSE,0,0);
    DWORD result=WaitForSingleObject(pi.hProcess,5000);
    CloseHandle(pi.hProcess);
    return ok && result==WAIT_OBJECT_0?0:13;
}
