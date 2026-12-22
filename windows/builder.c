#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shlobj.h>
#include <shellapi.h>
#include <stdio.h>
#include <wchar.h>
#include <share.h>
#include <io.h>
#include <process.h>
#include "dialog.h"
#include "layout.h"
#include "../xbox/assets/pack_assets.h"

int reconstruct(const uint8_t *,uint8_t *);
int convert_pack(FILE *,FILE *,FILE *,void (*)(unsigned));
static HWND window;
static wchar_t cue[MAX_PATH],bin[MAX_PATH],parent[MAX_PATH],target[MAX_PATH];
static const wchar_t *files[]={L"Data.pak",L"Audio.pak",L"default.xbe",L"SCUS-94228.cue"};
static const char *hashes[]={HASH_Data,HASH_Audio,HASH_XBE,HASH_Cue};
static const char cueText[]="FILE \"Data.pak\" BINARY\r\n  TRACK 01 MODE2/2352\r\n    INDEX 01 00:00:00\r\n";
static const wchar_t *messages[]={
    L"Verified. Copy the OpenSpyroX folder to your Xbox.",
    L"Choose a single-track MODE2/2352 CUE starting at 00:00:00.",
    L"Choose the BIN named in the CUE, in the same folder.",
    L"Unsupported or damaged BIN. Use the original US SCUS-94228 disc.",
    L"Choose a writable local folder with a shorter path.",
    L"OpenSpyroX already exists here. Choose a different folder.",
    L"Insufficient space. Allow 3 GB for the new installation.",
    L"Could not read the disc or write the output. Check permissions and disk space.",
    L"Output verification failed. No installation was published.",
    L"Could not finish the build. Check the destination and try again."
};
enum { UPDATE=WM_APP+1, DONE };
static void report(int percent,const wchar_t *message){
    if(window)PostMessageW(window,UPDATE,percent,(LPARAM)message);
}
static void progress(unsigned page){report(15+page*62/PAGES_PACK,L"Converting game data and stereo audio...");}

static int join(wchar_t *out,const wchar_t *dir,const wchar_t *file){
    size_t n=wcslen(dir);
    if(!n || n+wcslen(file)+2>MAX_PATH)return 0;
    wcscpy(out,dir);
    if(dir[n-1]!=L'\\')wcscat(out,L"\\");
    wcscat(out,file);
    return 1;
}
static int cueBin(const wchar_t *path,wchar_t *out){
    char raw[4097],name[1024],a[24],b[24],c[24],d[24],e[24],f[24],g[24],h[24],extra;
    FILE *in=_wfopen(path,L"rb");
    if(!in)return 0;
    size_t n=fread(raw,1,sizeof raw,in);
    int ok=feof(in) && !ferror(in);
    fclose(in);
    if(!ok || n>=sizeof raw || memchr(raw,0,n))return 0;
    raw[n]=0;
    int utf8=n>=3 && !memcmp(raw,"\xef\xbb\xbf",3);
    if(sscanf(raw+3*utf8," %23s \"%1023[^\"]\" %23s %23s %23s %23s %23s %23s %23s %c",
              a,name,b,c,d,e,f,g,h,&extra)!=9 ||
       _stricmp(a,"FILE") || _stricmp(b,"BINARY") || _stricmp(c,"TRACK") ||
       strcmp(d,"01") || _stricmp(e,"MODE2/2352") || _stricmp(f,"INDEX") ||
       strcmp(g,"01") || strcmp(h,"00:00:00") || strpbrk(name,"/\\:"))return 0;
    wchar_t dir[MAX_PATH],leaf[MAX_PATH];
    if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,name,-1,leaf,MAX_PATH) &&
       !MultiByteToWideChar(CP_ACP,0,name,-1,leaf,MAX_PATH))return 0;
    DWORD len=GetFullPathNameW(path,MAX_PATH,dir,NULL);
    if(!len || len>=MAX_PATH)return 0;
    wchar_t *p=wcsrchr(dir,L'\\');
    if(!p || !wcscmp(leaf,L".") || !wcscmp(leaf,L".."))return 0;
    p[1]=0;
    return join(out,dir,leaf);
}

static int verify(FILE *file,const uint8_t *expected){
    BCRYPT_ALG_HANDLE alg=NULL;
    BCRYPT_HASH_HANDLE hash=NULL;
    uint8_t digest[32];
    static unsigned char buffer[1024*1024];
    int ok=0;
    if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,NULL,0)<0)return 0;
    if(BCryptCreateHash(alg,&hash,NULL,0,NULL,0,0)<0)goto end;
    size_t n;
    while((n=fread(buffer,1,sizeof buffer,file))){
        if(BCryptHashData(hash,buffer,(ULONG)n,0)<0)goto end;
    }
    ok=feof(file) && !ferror(file) && BCryptFinishHash(hash,digest,32,0)>=0 &&
        !memcmp(digest,expected,32);
end:
    if(hash)BCryptDestroyHash(hash);
    BCryptCloseAlgorithmProvider(alg,0);
    return ok;
}
static int check_output(const wchar_t *path,const char *hex){
    uint8_t digest[32];
    for(int i=0;i<32;i++){
        unsigned byte;
        if(sscanf(hex+2*i,"%2x",&byte)!=1)return 0;
        digest[i]=byte;
    }
    FILE *file=_wfopen(path,L"rb");
    if(!file)return 0;
    int ok=verify(file,digest);
    fclose(file);
    return ok;
}
static int write_file(const wchar_t *path,const void *data,size_t size){
    FILE *file=_wfopen(path,L"wb");
    if(!file)return 0;
    int ok=fwrite(data,1,size,file)==size;
    return !fclose(file) && ok;
}
static int assemble(FILE *source,const wchar_t *path){
    HRSRC res=FindResourceW(NULL,MAKEINTRESOURCEW(ID_TEMPLATE),RT_RCDATA);
    if(!res || SizeofResource(NULL,res)!=IMAGE_SIZE)return 0;
    const void *src=LockResource(LoadResource(NULL,res));
    if(!src)return 0;
    HANDLE map=CreateFileMappingW((HANDLE)_get_osfhandle(_fileno(source)),NULL,PAGE_READONLY,0,0,NULL);
    if(!map)return 0;
    const uint8_t *disc=MapViewOfFile(map,FILE_MAP_READ,0,0,TOTAL_PACK);
    uint8_t *image=malloc(IMAGE_SIZE);
    int ok=0;
    if(disc && image){
        memcpy(image,src,IMAGE_SIZE);
        ok=reconstruct(disc,image) && write_file(path,image,IMAGE_SIZE);
    }
    free(image);
    if(disc)UnmapViewOfFile(disc);
    CloseHandle(map);
    return ok;
}
static int build(void){
    wchar_t expected[MAX_PATH],actual[MAX_PATH],stage[MAX_PATH],paths[4][MAX_PATH];
    report(1,L"Checking the CUE and BIN...");
    if(!cueBin(cue,expected))return 1;
    DWORD n=GetFullPathNameW(bin,MAX_PATH,actual,NULL);
    if(!n || n>=MAX_PATH || _wcsicmp(actual,expected))return 2;
    if(!*parent || wcslen(parent)>MAX_PATH-56 || !join(target,parent,L"OpenSpyroX"))return 4;
    if(GetFileAttributesW(target)!=INVALID_FILE_ATTRIBUTES)return 5;
    ULARGE_INTEGER available;
    if(!GetDiskFreeSpaceExW(parent,&available,NULL,NULL))return 4;
    if(available.QuadPart<3000000000ULL)return 6;
    FILE *in=_wfsopen(bin,L"rb",_SH_DENYWR);
    if(!in)return 2;
    int status=3;
    report(5,L"Verifying US disc SHA-256...");
    if(_filelengthi64(_fileno(in))!=TOTAL_PACK || !verify(in,disc_pack))goto finish;
    status=4;
    wchar_t leaf[36];
    swprintf(leaf,36,L"OpenSpyroX-%08lx.tmp",GetCurrentProcessId());
    if(!join(stage,parent,leaf) || !CreateDirectoryW(stage,NULL))goto finish;
    for(int i=0;i<4;i++)join(paths[i],stage,files[i]);
    status=7;
    FILE *data=_wfopen(paths[0],L"wb"),*audio=_wfopen(paths[1],L"wb");
    int ok=data && audio && convert_pack(in,data,audio,progress);
    if(data && fclose(data))ok=0;
    if(audio && fclose(audio))ok=0;
    report(78,L"Reconstructing the Xbox executable...");
    if(!ok || !assemble(in,paths[2]) || !write_file(paths[3],cueText,sizeof cueText-1))goto cleanup;
    status=8;
    for(int i=0;i<4;i++){
        report(80+i*5,L"Checking the generated files...");
        if(!check_output(paths[i],hashes[i]))goto cleanup;
    }
    if(MoveFileW(stage,target)){status=0;goto finish;}
    status=9;
cleanup:
    for(int i=0;i<4;i++)DeleteFileW(paths[i]);
    RemoveDirectoryW(stage);
finish:
    fclose(in);
    return status;
}
static unsigned __stdcall worker(void *unused){
    (void)unused;
    int status=build();
    PostMessageW(window,DONE,status,0);
    return 0;
}
static void browse(int id){
    wchar_t path[MAX_PATH]={0},pair[MAX_PATH];
    if(id==ID_DEST){
        BROWSEINFOW bi={.hwndOwner=window,.lpszTitle=L"Choose where to create the OpenSpyroX folder",
            .ulFlags=BIF_RETURNONLYFSDIRS|BIF_NEWDIALOGSTYLE};
        PIDLIST_ABSOLUTE pid=SHBrowseForFolderW(&bi);
        if(!pid)return;
        int ok=SHGetPathFromIDListW(pid,path);
        CoTaskMemFree(pid);
        if(!ok)return;
    }else{
        OPENFILENAMEW of={.lStructSize=sizeof of,.hwndOwner=window,.lpstrFile=path,
            .nMaxFile=MAX_PATH,.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST,
            .lpstrFilter=id==ID_CUE?L"CUE sheets\0*.cue\0":L"BIN images\0*.bin\0"};
        if(!GetOpenFileNameW(&of))return;
        if(id==ID_CUE)SetDlgItemTextW(window,ID_BIN,cueBin(path,pair)?pair:L"");
    }
    SetDlgItemTextW(window,id,path);
}
static int busy;
static void controls(int running){
    busy=running;
    int ids[]={IDOK,IDCANCEL,ID_CUE,ID_BIN,ID_DEST,ID_FIND_CUE,ID_FIND_BIN,ID_FIND_DEST};
    for(unsigned i=0;i<sizeof ids/sizeof *ids;i++)EnableWindow(GetDlgItem(window,ids[i]),!busy);
    EnableWindow(GetDlgItem(window,ID_OPEN),FALSE);
}
static INT_PTR CALLBACK dialog(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
    case WM_INITDIALOG:
        window=hwnd;
        for(int id=ID_CUE;id<=ID_DEST;id++)SendDlgItemMessageW(hwnd,id,EM_SETLIMITTEXT,MAX_PATH-1,0);
        return TRUE;
    case WM_CLOSE:
        if(!busy)EndDialog(hwnd,0);
        return TRUE;
    case UPDATE:
        SendDlgItemMessageW(hwnd,ID_PROGRESS,PBM_SETPOS,wp,0);
        SetDlgItemTextW(hwnd,ID_STATUS,(const wchar_t *)lp);
        return TRUE;
    case DONE:
        controls(0);
        EnableWindow(GetDlgItem(hwnd,ID_OPEN),!wp);
        SendDlgItemMessageW(hwnd,ID_PROGRESS,PBM_SETPOS,wp?0:100,0);
        SetDlgItemTextW(hwnd,ID_STATUS,messages[wp]);
        return TRUE;
    case WM_COMMAND:
        if(busy)return TRUE;
        switch(LOWORD(wp)){
        case ID_FIND_CUE: case ID_FIND_BIN: case ID_FIND_DEST:
            browse(LOWORD(wp)-ID_FIND_CUE+ID_CUE);
            break;
        case ID_OPEN: ShellExecuteW(hwnd,L"open",target,NULL,NULL,SW_SHOWNORMAL);break;
        case IDCANCEL: EndDialog(hwnd,0);break;
        case IDOK:{
            GetDlgItemTextW(hwnd,ID_CUE,cue,MAX_PATH);
            GetDlgItemTextW(hwnd,ID_BIN,bin,MAX_PATH);
            GetDlgItemTextW(hwnd,ID_DEST,parent,MAX_PATH);
            controls(1);
            uintptr_t thread=_beginthreadex(NULL,0,worker,NULL,0,NULL);
            if(thread)CloseHandle((HANDLE)thread);
            else PostMessageW(hwnd,DONE,9,0);
            break;
        }
        default:return FALSE;
        }
        return TRUE;
    }
    return FALSE;
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE prev,LPWSTR cmd,int show){
    (void)prev;(void)cmd;(void)show;
    int argc;
    wchar_t **args=CommandLineToArgvW(GetCommandLineW(),&argc);
    if(!args)return 10;
    if(argc>1){
        if(argc!=5 || wcscmp(args[1],L"--build") || wcslen(args[2])>=MAX_PATH ||
           wcslen(args[3])>=MAX_PATH || wcslen(args[4])>=MAX_PATH)return 10;
        wcscpy(cue,args[2]);wcscpy(bin,args[3]);wcscpy(parent,args[4]);
        LocalFree(args);
        return build();
    }
    LocalFree(args);
    INITCOMMONCONTROLSEX ic={sizeof ic,ICC_PROGRESS_CLASS};
    InitCommonControlsEx(&ic);
    OleInitialize(NULL);
    INT_PTR result=DialogBoxW(instance,MAKEINTRESOURCEW(ID_MAIN),NULL,dialog);
    OleUninitialize();
    return result<0?10:0;
}
