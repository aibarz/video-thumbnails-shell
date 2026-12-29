#define NOMINMAX
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

using Bytes=std::vector<unsigned char>;
static uint32_t le(const Bytes& b,size_t p,unsigned n) {
    uint32_t v=0; for(unsigned j=0;j<n;j++) v|=uint32_t(b[p+j])<<(8*j); return v;
}
static bool marker(const Bytes& b,size_t p) {
    if(p+4>b.size() || b[p] || b[p+1] || b[p+2]!=1) return false;
    auto t=b[p+3]; return t==0xfc || t==0xfd || t==0xfa || t==0xf9;
}
static std::string hex(const Bytes& b,size_t p,size_t n) {
    std::ostringstream s; s<<std::hex<<std::setfill('0');
    for(size_t j=0;j<n && p+j<b.size();j++) {
        if(j) s<<' '; s<<std::setw(2)<<unsigned(b[p+j]);
    } return s.str();
}
static std::string codec(const Bytes& b,size_t p,size_t n) {
    int avc=0,hevc=0; size_t end=std::min(b.size(),p+std::min<size_t>(n,512));
    for(size_t i=p;i+4<end;i++) {
        size_t k=0;
        if(b[i]==0 && b[i+1]==0 && b[i+2]==1) k=3;
        else if(i+5<end && b[i]==0 && b[i+1]==0 && b[i+2]==0 && b[i+3]==1) k=4;
        if(!k || i+k>=end) continue;
        unsigned c=b[i+k], a=c&31, h=(c>>1)&63;
        if(!(c&128)) {
            if(a==5 || a==7 || a==8) avc++;
            if(h>=16 && h<=23) hevc++;
            if(h>=32 && h<=34) hevc+=2;
        }
        i+=k;
    }
    if(hevc>=2 && hevc>avc) return "HEVC/H.265 (indicativo)";
    if(avc>=2 && avc>hevc) return "AVC/H.264 (indicativo)";
    return "sin confirmar";
}
static std::string nalTypes(const Bytes& b,size_t p,size_t n) {
    std::ostringstream o; size_t end=p+std::min({n,b.size()-p,size_t(4096)}); unsigned count=0;
    for(size_t i=p;i+4<end && count<12;i++) {
        size_t k=0;
        if(!b[i] && !b[i+1] && !b[i+2] && b[i+3]==1) k=4;
        else if(!b[i] && !b[i+1] && b[i+2]==1) k=3;
        if(!k || i+k>=end) continue;
        unsigned v=b[i+k];
        if(count++) o<<", ";
        o<<"AVC:"<<(v&31)<<"/HEVC:"<<((v>>1)&63);
        i+=k;
    }
    return count?o.str():"sin prefijos";
}
static std::string report(const wchar_t* path,size_t raw) {
    HANDLE h=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                         nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE) return "ERROR: no se pudo abrir el archivo.\r\n";
    LARGE_INTEGER size{}; if(!GetFileSizeEx(h,&size) || size.QuadPart<0) {
        CloseHandle(h); return "ERROR: no se pudo leer el tamaño.\r\n";
    }
    const size_t limit=2*1024*1024;
    Bytes b(static_cast<size_t>(std::min<LONGLONG>(size.QuadPart,limit)));
    size_t read=0; bool good=true;
    while(read<b.size()) {
        DWORD got=0;
        if(!ReadFile(h,b.data()+read,static_cast<DWORD>(std::min<size_t>(65536,b.size()-read)),&got,nullptr)) {good=false;break;}
        if(!got) break; read+=got;
    }
    CloseHandle(h); b.resize(read);
    if(!good) return "ERROR: lectura incompleta.\r\n";
    std::ostringstream o;
    o<<"XMEye Header Inspector 1.0\r\n";
    o<<"Tamano del archivo: "<<size.QuadPart<<" bytes\r\n";
    o<<"Bytes examinados: "<<b.size()<<"\r\n";
    o<<"No se incluye nombre ni ruta del archivo.\r\n\r\n";
    std::string kind="desconocido";
    if(b.size()>=12 && hex(b,0,4)=="52 49 46 46") kind="RIFF";
    if(b.size()>=12 && hex(b,0,4)=="52 49 46 46" && hex(b,8,4)=="41 56 49 20") kind="RIFF/AVI";
    if(b.size()>=8 && hex(b,4,4)=="66 74 79 70") kind="ISO BMFF/MP4";
    if(b.size()>=4 && hex(b,0,4)=="1a 45 df a3") kind="EBML/Matroska";
    if(b.size()>=3 && !b[0] && !b[1] && (b[2]==1 || (b[2]==0 && b.size()>3 && b[3]==1))) kind="Annex B o envoltorio con marcadores";
    o<<"Firma inicial: "<<kind<<"\r\n";
    size_t p=0,records=0,video=0,firstFC=SIZE_MAX,shown=0,skipped=0;
    std::string detected="sin confirmar";
    while(p+4<=b.size() && records<4096) {
        if(!marker(b,p)) {p++;skipped++;continue;}
        unsigned t=b[p+3]; size_t head=0; uint32_t payload=0;
        if(t==0xfc) {head=16;if(p+head>b.size()) break;payload=le(b,p+12,4);}
        if(t==0xfd) {head=8;if(p+head>b.size()) break;payload=le(b,p+4,4);}
        if(t==0xfa) {head=8;if(p+head>b.size()) break;payload=le(b,p+6,2);}
        if(t==0xf9) {head=24;if(p+head>b.size()) break;}
        if(payload>64*1024*1024) {p++;skipped++;continue;}
        if(t==0xfc || t==0xfd) {
            video++;
            // Inter-frame AVC slices can resemble HEVC parameter sets.
            if(t==0xfc) {
                auto c=codec(b,p+head,payload);
                if(c!="sin confirmar") detected=c;
            }
        }
        bool first=t==0xfc && firstFC==SIZE_MAX;
        if(first) {
            firstFC=p;
            o<<"NAL del primer FC (tipos candidatos): "<<nalTypes(b,p+head,payload)<<"\r\n";
        }
        if(shown<32 || first) {
            o<<"Offset "<<p<<" (0x"<<std::hex<<p<<std::dec<<") tipo "
             <<std::hex<<std::uppercase<<t<<std::nouppercase<<std::dec
             <<" cabecera="<<head<<" carga="<<payload<<"\r\n";
            o<<"  "<<hex(b,p,head)<<"\r\n"; shown++;
        }
        records++;
        if(payload>b.size()-(p+head)) break;
        p+=head+payload;
    }
    o<<"\r\nResumen de marcadores candidatos: "<<records<<", video="<<video
     <<", bytes omitidos antes/entre candidatos="<<skipped<<"\r\n";
    o<<"Primer FC: "; if(firstFC==SIZE_MAX) o<<"no encontrado"; else o<<firstFC;
    o<<"\r\nCodec candidato: "<<detected<<"\r\n";
    o<<"El analisis es heuristico; no confirma el formato.\r\n";
    if(raw) {
        o<<"\r\nBytes iniciales solicitados ("<<std::min(raw,b.size())
         <<"). Pueden contener datos multimedia o identificadores.\r\n";
        for(size_t i=0;i<std::min(raw,b.size());i+=16) {
            o<<std::hex<<std::setw(8)<<std::setfill('0')<<i<<"  "
             <<hex(b,i,std::min<size_t>(16,std::min(raw,b.size())-i))<<"\r\n";
        }
    }
    return o.str();
}
static std::wstring wide(const std::string& s) {
    int n=MultiByteToWideChar(CP_UTF8,0,s.data(),(int)s.size(),nullptr,0);
    std::wstring w(n,L'\0'); if(n) MultiByteToWideChar(CP_UTF8,0,s.data(),(int)s.size(),w.data(),n); return w;
}
static HWND win,preview,check,combo,saveBtn,openBtn,label;
static std::wstring selected;
static std::string current;
static void refresh() {
    if(selected.empty()) return;
    size_t raw=0;
    if(SendMessageW(check,BM_GETCHECK,0,0)==BST_CHECKED) {
        LRESULT i=SendMessageW(combo,CB_GETCURSEL,0,0);
        raw=i==2?65536:i==1?4096:256;
    }
    current=report(selected.c_str(),raw);
    auto w=wide(current); SetWindowTextW(preview,w.c_str()); EnableWindow(saveBtn,TRUE);
}
static void openFile() {
    wchar_t path[32768]={};
    OPENFILENAMEW d{}; d.lStructSize=sizeof(d); d.hwndOwner=win; d.lpstrFile=path;
    d.nMaxFile=32768; d.lpstrFilter=L"Videos y archivos\\0*.h264;*.h265;*.hevc;*.avi;*.mp4;*.dav;*.264;*.265\\0Todos los archivos\\0*.*\\0\\0";
    d.lpstrFilter=L"Videos y archivos\0*.h264;*.h265;*.hevc;*.avi;*.mp4;*.dav;*.264;*.265\0Todos los archivos\0*.*\0\0";
    d.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
    if(GetOpenFileNameW(&d)) {selected=path; refresh();}
}
static void saveFile() {
    if(current.empty()) return;
    wchar_t path[32768]=L"cabecera.txt"; OPENFILENAMEW d{}; d.lStructSize=sizeof(d);
    d.hwndOwner=win; d.lpstrFile=path; d.nMaxFile=32768; d.lpstrDefExt=L"txt";
    d.lpstrFilter=L"Informe de texto\0*.txt\0\0";
    d.Flags=OFN_OVERWRITEPROMPT|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
    if(!GetSaveFileNameW(&d)) return;
    HANDLE h=CreateFileW(path,GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE) {MessageBoxW(win,L"No se pudo guardar el informe.",L"Error",MB_ICONERROR);return;}
    DWORD n=0; BOOL ok=WriteFile(h,current.data(),(DWORD)current.size(),&n,nullptr);
    CloseHandle(h);
    if(!ok || n!=current.size()) MessageBoxW(win,L"El informe no se guardó completo.",L"Error",MB_ICONERROR);
}
static void layout(HWND h) {
    RECT r; GetClientRect(h,&r); int w=r.right, ht=r.bottom;
    MoveWindow(openBtn,12,12,130,30,TRUE); MoveWindow(saveBtn,150,12,130,30,TRUE);
    MoveWindow(check,12,52,std::max(180,w-170),26,TRUE);
    MoveWindow(combo,std::max(190,w-150),52,138,100,TRUE);
    MoveWindow(label,12,83,std::max(100,w-24),40,TRUE);
    MoveWindow(preview,12,125,std::max(100,w-24),std::max(50,ht-137),TRUE);
}
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM wp,LPARAM lp) {
    switch(m) {
    case WM_CREATE: {
        win=h;
        auto make=[&](const wchar_t* cls,const wchar_t* txt,DWORD style,int id) {
            HWND c=CreateWindowExW(0,cls,txt,WS_CHILD|WS_VISIBLE|style,0,0,0,0,h,(HMENU)(INT_PTR)id,GetModuleHandleW(nullptr),nullptr);
            SendMessageW(c,WM_SETFONT,(WPARAM)GetStockObject(DEFAULT_GUI_FONT),TRUE); return c;
        };
        openBtn=make(L"BUTTON",L"Elegir archivo",BS_PUSHBUTTON,1);
        saveBtn=make(L"BUTTON",L"Guardar informe",BS_PUSHBUTTON,2); EnableWindow(saveBtn,FALSE);
        check=make(L"BUTTON",L"Incluir bytes iniciales",BS_AUTOCHECKBOX,3);
        combo=make(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL,4);
        for(auto s:{L"256 bytes",L"4 KiB",L"64 KiB"}) SendMessageW(combo,CB_ADDSTRING,0,(LPARAM)s);
        SendMessageW(combo,CB_SETCURSEL,0,0); EnableWindow(combo,FALSE);
        label=make(L"STATIC",L"Los bytes y cabeceras pueden contener imagen, audio o identificadores. Revisa el informe antes de compartirlo.",0,5);
        preview=make(L"EDIT",L"Elige un archivo para examinarlo.",ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL|WS_HSCROLL|WS_BORDER,6);
        layout(h); return 0;
    }
    case WM_SIZE: layout(h);return 0;
    case WM_COMMAND:
        if(LOWORD(wp)==1) openFile();
        else if(LOWORD(wp)==2) saveFile();
        else if(LOWORD(wp)==3 && HIWORD(wp)==BN_CLICKED) {
            EnableWindow(combo,SendMessageW(check,BM_GETCHECK,0,0)==BST_CHECKED); refresh();
        } else if(LOWORD(wp)==4 && HIWORD(wp)==CBN_SELCHANGE) refresh();
        return 0;
    case WM_DESTROY: PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(h,m,wp,lp);
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,LPWSTR,int show) {
    int argc=0; wchar_t** argv=CommandLineToArgvW(GetCommandLineW(),&argc);
    if(argv && argc==4 && std::wstring(argv[1])==L"--report") {
        std::string result=report(argv[2],0);
        if(result.rfind("ERROR:",0)==0) {LocalFree(argv);return 2;}
        HANDLE out=CreateFileW(argv[3],GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(out==INVALID_HANDLE_VALUE) {LocalFree(argv);return 3;}
        DWORD n=0; BOOL ok=WriteFile(out,result.data(),(DWORD)result.size(),&n,nullptr);
        CloseHandle(out); LocalFree(argv); return ok && n==result.size()?0:4;
    }
    if(argv) LocalFree(argv);
    WNDCLASSW c{}; c.lpfnWndProc=proc; c.hInstance=inst; c.lpszClassName=L"XmHeaderInspector";
    c.hCursor=LoadCursorW(nullptr,IDC_ARROW); c.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);
    if(!RegisterClassW(&c)) return 1;
    HWND h=CreateWindowExW(0,c.lpszClassName,L"Inspector de cabeceras XMEye",WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,CW_USEDEFAULT,760,560,nullptr,nullptr,inst,nullptr);
    if(!h) return 1; ShowWindow(h,show); UpdateWindow(h);
    MSG msg; while(GetMessageW(&msg,nullptr,0,0)>0) {TranslateMessage(&msg);DispatchMessageW(&msg);}
    return 0;
}
