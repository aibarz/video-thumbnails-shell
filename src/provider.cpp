#define NOMINMAX
#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shobjidl.h>
#include <thumbcache.h>
#include <objidl.h>
#include <string>
#include <algorithm>
#include <fstream>
#include <vector>

// {710E302F-0DD1-4B5B-9620-9A914FE7824E}
static const CLSID CLSID_XmThumb={0x710e302f,0x0dd1,0x4b5b,{0x96,0x20,0x9a,0x91,0x4f,0xe7,0x82,0x4e}};
static HMODULE module;
static LONG objects=0, locks=0;
static std::wstring moduleDir() {
    wchar_t p[32768]; DWORD n=GetModuleFileNameW(module,p,32768);
    if(!n || n>=32768) return {};
    std::wstring s(p,n); return s.substr(0,s.find_last_of(L"\\/"));
}
static std::wstring vlcDirectory(const std::wstring& dir) {
    std::ifstream in(dir+L"\\vlc-path.txt",std::ios::binary);
    std::string s; std::getline(in,s);
    while(!s.empty() && (s.back()=='\r' || s.back()=='\n')) s.pop_back();
    if(s.empty()) return {};
    int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),(int)s.size(),nullptr,0);
    if(!n) return {};
    std::wstring w(n,L'\0'); MultiByteToWideChar(CP_UTF8,0,s.data(),(int)s.size(),w.data(),n);
    return w;
}
struct Temp {
    std::wstring dir,input,output;
    bool create(){
        wchar_t base[MAX_PATH], id[40]; GUID g;
        if(!GetTempPathW(MAX_PATH,base) || FAILED(CoCreateGuid(&g)) ||
           !StringFromGUID2(g,id,40)) return false;
        dir=std::wstring(base)+L"XmThumb-"+id;
        if(!CreateDirectoryW(dir.c_str(),nullptr)) return false;
        input=dir+L"\\source.h264"; output=dir+L"\\frame.bmp"; return true;
    }
    ~Temp(){ if(!output.empty()) DeleteFileW(output.c_str());
        if(!input.empty()) DeleteFileW(input.c_str());
        if(!dir.empty()) RemoveDirectoryW(dir.c_str()); }
};
static bool copyStream(IStream* stream,const std::wstring& path) {
    LARGE_INTEGER zero{}; stream->Seek(zero,STREAM_SEEK_SET,nullptr);
    HANDLE h=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_TEMPORARY,nullptr);
    if(h==INVALID_HANDLE_VALUE) return false;
    // The XMEye probe can need 2 MiB to reach the next keyframe. Allow more for decoding.
    const size_t limit=16*1024*1024; size_t total=0; bool ok=true;
    std::vector<char> buf(64*1024);
    while(total<limit) {
        ULONG got=0; HRESULT hr=stream->Read(buf.data(),(ULONG)std::min(buf.size(),limit-total),&got);
        if(FAILED(hr)) { ok=false; break; }
        if(!got) break;
        DWORD written=0;
        if(!WriteFile(h,buf.data(),got,&written,nullptr) || written!=got) {ok=false;break;}
        total+=got; if(hr==S_FALSE) break;
    }
    CloseHandle(h); return ok && total>0;
}
static DWORD runWorker(const std::wstring& exe,const std::wstring& vlc,const Temp& t) {
    // All arguments are absolute paths and cannot contain a quote on Windows.
    std::wstring cmd=L"\""+exe+L"\" \""+vlc+L"\" \""+t.input+L"\" \""+t.output+L"\"";
    STARTUPINFOW si{}; si.cb=sizeof(si); PROCESS_INFORMATION pi{};
    if(!CreateProcessW(exe.c_str(),cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi)) return 1000+GetLastError();
    HANDLE job=CreateJobObjectW(nullptr,nullptr);
    if(job) {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim{};
        lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        if(!SetInformationJobObject(job,JobObjectExtendedLimitInformation,&lim,sizeof(lim)) ||
           !AssignProcessToJobObject(job,pi.hProcess)) {CloseHandle(job);job=nullptr;}
    }
    DWORD wait=WaitForSingleObject(pi.hProcess,20000), code=1;
    if(wait==WAIT_OBJECT_0) GetExitCodeProcess(pi.hProcess,&code);
    else { TerminateProcess(pi.hProcess,1); WaitForSingleObject(pi.hProcess,2000); }
    if(job) CloseHandle(job);
    CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
    return wait==WAIT_OBJECT_0 ? code : 2000;
}
class Provider final: public IInitializeWithStream, public IThumbnailProvider {
    LONG refs=1; IStream* stream=nullptr;
public:
    Provider(){InterlockedIncrement(&objects);}
    ~Provider(){if(stream) stream->Release();InterlockedDecrement(&objects);}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid,void** out) override {
        if(!out) return E_POINTER; *out=nullptr;
        if(riid==IID_IUnknown || riid==__uuidof(IInitializeWithStream)) *out=static_cast<IInitializeWithStream*>(this);
        else if(riid==__uuidof(IThumbnailProvider)) *out=static_cast<IThumbnailProvider*>(this);
        else return E_NOINTERFACE;
        AddRef(); return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override {return InterlockedIncrement(&refs);}
    ULONG STDMETHODCALLTYPE Release() override {ULONG n=InterlockedDecrement(&refs);if(!n) delete this;return n;}
    HRESULT STDMETHODCALLTYPE Initialize(IStream* s,DWORD) override {
        if(!s) return E_INVALIDARG; if(stream) return HRESULT_FROM_WIN32(ERROR_ALREADY_INITIALIZED);
        stream=s; stream->AddRef(); return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetThumbnail(UINT cx,HBITMAP* bitmap,WTS_ALPHATYPE* alpha) override {
        if(!bitmap || !alpha) return E_POINTER; *bitmap=nullptr; *alpha=WTSAT_UNKNOWN;
        if(!stream || !cx) return E_INVALIDARG;
        std::wstring dir=moduleDir(), vlc=vlcDirectory(dir);
        if(vlc.empty()) return MAKE_HRESULT(1,FACILITY_ITF,0x201);
        Temp t;
        if(!t.create()) return MAKE_HRESULT(1,FACILITY_ITF,0x202);
        if(!copyStream(stream,t.input)) return MAKE_HRESULT(1,FACILITY_ITF,0x203);
        DWORD worker=runWorker(dir+L"\\thumb-worker.exe",vlc,t);
        if(worker) return MAKE_HRESULT(1,FACILITY_ITF,0x300+(worker%0x400));
        HBITMAP h=(HBITMAP)LoadImageW(nullptr,t.output.c_str(),IMAGE_BITMAP,0,0,LR_LOADFROMFILE|LR_CREATEDIBSECTION);
        if(!h) return MAKE_HRESULT(1,FACILITY_ITF,0x204);
        BITMAP b{}; GetObjectW(h,sizeof(b),&b);
        if(b.bmWidth<=0 || b.bmHeight<=0) {DeleteObject(h);return E_FAIL;}
        if((UINT)std::max(b.bmWidth,b.bmHeight)>cx) {
            double ratio=double(cx)/std::max(b.bmWidth,b.bmHeight);
            int w=std::max(1,int(b.bmWidth*ratio)), ht=std::max(1,int(b.bmHeight*ratio));
            BITMAPINFO bi{}; bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
            bi.bmiHeader.biWidth=w; bi.bmiHeader.biHeight=-ht; bi.bmiHeader.biPlanes=1;
            bi.bmiHeader.biBitCount=32; bi.bmiHeader.biCompression=BI_RGB;
            void* bits=nullptr; HBITMAP scaled=CreateDIBSection(nullptr,&bi,DIB_RGB_COLORS,&bits,nullptr,0);
            HDC a=CreateCompatibleDC(nullptr), c=CreateCompatibleDC(nullptr);
            if(!scaled || !a || !c) {if(scaled)DeleteObject(scaled);if(a)DeleteDC(a);if(c)DeleteDC(c);DeleteObject(h);return E_FAIL;}
            HGDIOBJ oa=SelectObject(a,h), oc=SelectObject(c,scaled);
            SetStretchBltMode(c,HALFTONE); SetBrushOrgEx(c,0,0,nullptr);
            BOOL ok=StretchBlt(c,0,0,w,ht,a,0,0,b.bmWidth,b.bmHeight,SRCCOPY);
            SelectObject(a,oa);SelectObject(c,oc);DeleteDC(a);DeleteDC(c);DeleteObject(h);
            if(!ok){DeleteObject(scaled);return E_FAIL;} h=scaled;
        }
        *bitmap=h; *alpha=WTSAT_RGB; return S_OK;
    }
};
class Factory final: public IClassFactory {
    LONG refs=1;
public:
    Factory(){InterlockedIncrement(&objects);}
    ~Factory(){InterlockedDecrement(&objects);}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** out) override {
        if(!out)return E_POINTER;*out=nullptr;
        if(id!=IID_IUnknown && id!=IID_IClassFactory)return E_NOINTERFACE;
        *out=static_cast<IClassFactory*>(this);AddRef();return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override{return InterlockedIncrement(&refs);}
    ULONG STDMETHODCALLTYPE Release() override{ULONG n=InterlockedDecrement(&refs);if(!n)delete this;return n;}
    HRESULT STDMETHODCALLTYPE CreateInstance(IUnknown* outer,REFIID id,void** out) override {
        if(outer)return CLASS_E_NOAGGREGATION;
        auto p=new(std::nothrow) Provider; if(!p)return E_OUTOFMEMORY;
        HRESULT hr=p->QueryInterface(id,out);p->Release();return hr;
    }
    HRESULT STDMETHODCALLTYPE LockServer(BOOL lock) override {
        if(lock)InterlockedIncrement(&locks);else InterlockedDecrement(&locks);return S_OK;
    }
};
BOOL WINAPI DllMain(HINSTANCE h,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH){module=h;DisableThreadLibraryCalls(h);} return TRUE;
}
extern "C" HRESULT __stdcall DllGetClassObject(REFCLSID id,REFIID iid,void** out) {
    if(id!=CLSID_XmThumb)return CLASS_E_CLASSNOTAVAILABLE;
    auto f=new(std::nothrow) Factory; if(!f)return E_OUTOFMEMORY;
    HRESULT hr=f->QueryInterface(iid,out); f->Release(); return hr;
}
extern "C" HRESULT __stdcall DllCanUnloadNow(){return objects==0 && locks==0?S_OK:S_FALSE;}
