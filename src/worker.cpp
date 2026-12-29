#define NOMINMAX
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <malloc.h>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

// libVLC 3 public C API, loaded from the user's existing VLC installation.
struct Frame {
    unsigned width=0, height=0, pitch=0;
    unsigned char* pixels=nullptr;
    HANDLE ready=CreateEventW(nullptr, TRUE, FALSE, nullptr);
    std::vector<unsigned char> snapshot;
    ~Frame(){ if(pixels) _aligned_free(pixels); if(ready) CloseHandle(ready); }
};
static unsigned __cdecl format(void **opaque, char *chroma, unsigned *w, unsigned *h,
                               unsigned *pitch, unsigned *lines) {
    auto f=static_cast<Frame*>(*opaque);
    if(!*w || !*h) return 0;
    double scale=std::min(1.0, std::min(512.0 / *w, 512.0 / *h));
    f->width=std::max(1u,static_cast<unsigned>(*w*scale));
    f->height=std::max(1u,static_cast<unsigned>(*h*scale));
    f->pitch=(f->width*4+31)&~31u;
    if(f->pixels) _aligned_free(f->pixels);
    f->pixels=static_cast<unsigned char*>(_aligned_malloc(size_t(f->pitch)*f->height,32));
    if(!f->pixels) return 0;
    memcpy(chroma,"RV32",4);
    *w=f->width; *h=f->height; *pitch=f->pitch; *lines=f->height;
    return 1;
}
static void* __cdecl lockFrame(void* opaque, void** planes) {
    planes[0]=static_cast<Frame*>(opaque)->pixels; return nullptr;
}
static void __cdecl unlockFrame(void*,void*,void* const*) {}
static void __cdecl displayFrame(void* opaque,void*) {
    auto f=static_cast<Frame*>(opaque);
    if(!f->pixels || !f->ready || WaitForSingleObject(f->ready,0)==WAIT_OBJECT_0) return;
    f->snapshot.assign(f->pixels,f->pixels+size_t(f->pitch)*f->height);
    SetEvent(f->ready);
}
static bool writeBmp(const wchar_t* path,const Frame& f) {
    if(f.snapshot.empty()) return false;
    BITMAPFILEHEADER file{}; BITMAPINFOHEADER info{};
    info.biSize=sizeof(info); info.biWidth=f.width; info.biHeight=static_cast<LONG>(f.height);
    info.biPlanes=1; info.biBitCount=32; info.biCompression=BI_RGB;
    info.biSizeImage=f.width*f.height*4;
    file.bfType=0x4d42; file.bfOffBits=sizeof(file)+sizeof(info);
    file.bfSize=file.bfOffBits+info.biSizeImage;
    HANDLE out=CreateFileW(path,GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(out==INVALID_HANDLE_VALUE) return false;
    DWORD n; bool ok=WriteFile(out,&file,sizeof(file),&n,nullptr) &&
        WriteFile(out,&info,sizeof(info),&n,nullptr);
    for(unsigned y=0;ok && y<f.height;y++)
        ok=WriteFile(out,f.snapshot.data()+size_t(f.height-1-y)*f.pitch,f.width*4,&n,nullptr)!=0 && n==f.width*4;
    CloseHandle(out); return ok;
}
struct DecodeSlot {
    HANDLE semaphore=nullptr; bool held=false;
    DecodeSlot() {
        semaphore=CreateSemaphoreW(nullptr,2,2,L"Local\\XmEyeThumbnailDecode-v1");
        if(semaphore) held=WaitForSingleObject(semaphore,3000)==WAIT_OBJECT_0;
    }
    ~DecodeSlot(){if(held) ReleaseSemaphore(semaphore,1,nullptr);if(semaphore) CloseHandle(semaphore);}
};
int wmain(int argc,wchar_t** argv) {
    if(argc!=4) return 2;
    DecodeSlot slot; if(!slot.held) return 8;
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
    std::wstring dir=argv[1], dll=dir+L"\\libvlc.dll", plugins=dir+L"\\plugins";
    SetDllDirectoryW(dir.c_str()); SetEnvironmentVariableW(L"VLC_PLUGIN_PATH",plugins.c_str());
    HMODULE mod=LoadLibraryW(dll.c_str()); if(!mod) return 3;
#define API(name, ret, ...) using name##_t=ret (__cdecl *)(__VA_ARGS__); auto name=reinterpret_cast<name##_t>(GetProcAddress(mod,#name)); if(!name) return 4
    API(libvlc_new,void*,int,const char* const*);
    API(libvlc_release,void,void*);
    API(libvlc_media_new_path,void*,void*,const char*);
    API(libvlc_media_release,void,void*);
    API(libvlc_media_player_new_from_media,void*,void*);
    API(libvlc_media_player_release,void,void*);
    API(libvlc_media_player_play,int,void*);
    API(libvlc_media_player_stop,void,void*);
    using Lock=void* (__cdecl*)(void*,void**);
    using Unlock=void (__cdecl*)(void*,void*,void* const*);
    using Display=void (__cdecl*)(void*,void*);
    using Format=unsigned (__cdecl*)(void**,char*,unsigned*,unsigned*,unsigned*,unsigned*);
    using Cleanup=void (__cdecl*)(void*);
    API(libvlc_video_set_callbacks,void,void*,Lock,Unlock,Display,void*);
    API(libvlc_video_set_format_callbacks,void,void*,Format,Cleanup);
    int len=WideCharToMultiByte(CP_UTF8,0,argv[2],-1,nullptr,0,nullptr,nullptr);
    if(!len) return 5;
    std::vector<char> path(len); WideCharToMultiByte(CP_UTF8,0,argv[2],-1,path.data(),len,nullptr,nullptr);
    const char* opts[]={"--no-audio","--no-video-title-show","--avcodec-hw=none","--no-plugins-cache","--quiet"};
    void* vlc=libvlc_new(5,opts); if(!vlc) return 6;
    void* media=libvlc_media_new_path(vlc,path.data());
    void* player=media?libvlc_media_player_new_from_media(media):nullptr;
    Frame f; bool ok=false;
    if(player && f.ready) {
        libvlc_video_set_callbacks(player,lockFrame,unlockFrame,displayFrame,&f);
        libvlc_video_set_format_callbacks(player,format,nullptr);
        if(libvlc_media_player_play(player)==0)
            ok=WaitForSingleObject(f.ready,15000)==WAIT_OBJECT_0;
        libvlc_media_player_stop(player);
        libvlc_media_player_release(player);
    }
    if(media) libvlc_media_release(media);
    libvlc_release(vlc);
    return ok && writeBmp(argv[3],f)?0:7;
}
