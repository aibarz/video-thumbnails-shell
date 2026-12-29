# XMEye thumbnails for Windows

Show previews of XMEye `.h264` recordings in Windows Explorer using an on-demand native thumbnail provider and the existing VLC 3 x64 installation with the XMEye demux plugin.

## Install on Windows x64

1. Download and extract the `xmthumb-win-x64.zip` release.
2. Open PowerShell in the extracted folder and run:

   ```powershell
   powershell -ExecutionPolicy Bypass -File .\install.ps1
   ```

3. Open a folder containing `.h264` files in Explorer and select large icons. Windows may reuse its thumbnail cache. Installation applies to the current Windows user.

The installer finds VLC in common locations. For another location use:

```powershell
powershell -ExecutionPolicy Bypass -File .\install.ps1 -VlcDirectory 'D:\Program Files\VideoLAN.VLC'
```

The existing VLC must include `plugins\demux\libxmeye_plugin.dll`. The plugin is maintained separately in [vlc-xmeye-demux](https://github.com/aibarz/vlc-xmeye-demux). No system service or startup task is installed. Rusty Files support depends on whether the application uses Windows thumbnail handlers. Linux and AVI are future work.

## Remove

```powershell
powershell -ExecutionPolicy Bypass -File "$env:LOCALAPPDATA\XmEyeThumbnails\uninstall.ps1"
```

The previous per-user `.h264` association is restored if this provider still owns it. Windows may retain cached images until its cache is refreshed. If a DLL is still loaded, close Explorer or sign out before deleting remaining files.

## How it works

Explorer calls an `IThumbnailProvider` when it needs an image. The provider reads up to 16 MiB from the supplied stream into a temporary file, launches a short-lived worker using libVLC, and returns a bitmap. The probe allowance covers the XMEye demuxer's need to find a keyframe in mid-GOP exports. Temporary files are deleted after the request. The worker runs below normal priority and permits two simultaneous decodes per Windows session. The provider times out the worker after 20 seconds. No recording is uploaded or modified.

The current validation used XMEye files with HEVC payloads despite their `.h264` extension. Raw H.264 and other XMEye variants need separate validation. If a file has no decodable keyframe in the sampled portion, no thumbnail is returned.

## Build

GitHub Actions builds the x64 DLL and worker with MSVC. The workflow uploads the package as an artifact. Build output contains no recordings or VLC binaries.

## Source

- `src/provider.cpp` implements the native COM provider.
- `src/worker.cpp` decodes one frame through libVLC.
- `scripts/install.ps1` and `scripts/uninstall.ps1` manage per-user registration.
