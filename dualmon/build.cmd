@echo off
rem Needs Visual Studio with C++, CMake and vcpkg components.
rem Set VS if vswhere cannot find it (for example a preview edition).
setlocal
if not defined VS for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -prerelease -property installationPath`) do set VS=%%i
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
set PATH=%VS%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;%VS%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja;%PATH%
cd /d "%~dp0"
"%VS%\VC\vcpkg\vcpkg.exe" install --triplet x64-windows-static --x-install-root=out\deps || exit /b 1
set D=%~dp0out\deps\x64-windows-static
set D=%D:\=/%
cmake -S .. -B out\build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="%D%" -DZLIB_LIBRARY="%D%/lib/libzs.lib" -DOPENSSL_ROOT_DIR="%D%" -DOPENSSL_USE_STATIC_LIBS=ON -DOPENSSL_MSVC_STATIC_RT=ON -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded -DBUILD_SHARED_LIBS=OFF -DBUILD_TESTING=OFF -DWITH_FFMPEG=OFF -DWITH_SWSCALE=OFF -DWITH_CAIRO=OFF -DWITH_OPUS=OFF -DWITH_CLIENT_SDL=OFF -DWITH_SERVER=OFF -DWITH_MEDIA_FOUNDATION=ON -DWITH_MANPAGES=OFF -DCHANNEL_URBDRC=OFF -DWITH_WINPR_TOOLS=OFF || exit /b 1
cmake --build out\build --target wfreerdp || exit /b 1
