#include "game/trackpad.hpp"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>
#include <GL/gl.h>
#include <algorithm>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <system_error>

void installPad(){}
void enablePad(bool){}
PadInput readPad(){return {};}
void uninstallPad(){}
void finishGPU(){glFinish();}
void revealRun(const wchar_t* path){ShellExecuteW(nullptr,L"open",path,nullptr,nullptr,SW_SHOWNORMAL);}

namespace {
namespace fs = std::filesystem;

struct CloseWinHandle {
    void operator()(HANDLE handle) const noexcept { CloseHandle(handle); }
};
using WinHandle = std::unique_ptr<void, CloseWinHandle>;

[[noreturn]] void movieSystemError(const char* message) {
    throw std::system_error(static_cast<int>(GetLastError()), std::system_category(), message);
}

std::wstring findFfmpeg() {
    const auto pathLength = GetEnvironmentVariableW(L"PATH", nullptr, 0);
    std::wstring path(pathLength, L'\0');
    if (pathLength) {
        const auto copied = GetEnvironmentVariableW(L"PATH", path.data(), pathLength);
        if (copied && copied < pathLength) {
            const auto required = SearchPathW(path.c_str(), L"ffmpeg.exe", nullptr, 0, nullptr, nullptr);
            std::wstring executable(required, L'\0');
            if (required) {
                const auto written = SearchPathW(path.c_str(), L"ffmpeg.exe", nullptr, required, executable.data(), nullptr);
                if (written && written < required) {
                    executable.resize(written);
                    return executable;
                }
            }
        }
    }
    throw std::runtime_error("FFmpeg was not found on PATH. Add the bin folder of a Windows FFmpeg build with libx264 to PATH and restart Kinetika.");
}

struct MovieEncoder {
    int width{}, height{};
    fs::path output, partial, log;
    WinHandle input, process;
    bool ownsPartial = false;

    ~MovieEncoder() {
        if (process && WaitForSingleObject(process.get(), 0) == WAIT_TIMEOUT) {
            TerminateProcess(process.get(), 1);
            WaitForSingleObject(process.get(), 5000);
        }
        if (ownsPartial) DeleteFileW(partial.c_str());
    }
};
}

void* startMovie(const wchar_t* file, int width, int height) {
    if (width <= 0 || height <= 0) throw std::runtime_error("Invalid movie dimensions");
    const auto executable = findFfmpeg();
    auto encoder = std::make_unique<MovieEncoder>();
    encoder->width = width;
    encoder->height = height;
    encoder->output = fs::absolute(file);
    encoder->partial = encoder->output;
    encoder->partial += L".partial";
    encoder->log = encoder->output.parent_path() / L"ffmpeg.log";

    const auto partial = CreateFileW(encoder->partial.c_str(), GENERIC_WRITE, 0, nullptr,
                                    CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (partial == INVALID_HANDLE_VALUE) movieSystemError("Cannot create a temporary movie file");
    encoder->ownsPartial = true;
    CloseHandle(partial);

    SECURITY_ATTRIBUTES inheritable{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
    HANDLE readPipe = nullptr, writePipe = nullptr;
    if (!CreatePipe(&readPipe, &writePipe, &inheritable, 0)) movieSystemError("Cannot create FFmpeg input pipe");
    WinHandle readEnd(readPipe);
    encoder->input.reset(writePipe);
    if (!SetHandleInformation(writePipe, HANDLE_FLAG_INHERIT, 0)) movieSystemError("Cannot configure FFmpeg input pipe");

    const auto log = CreateFileW(encoder->log.c_str(), GENERIC_WRITE, FILE_SHARE_READ,
                                &inheritable, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (log == INVALID_HANDLE_VALUE) movieSystemError("Cannot create ffmpeg.log in the recording folder");
    WinHandle logFile(log);
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = readPipe;
    startup.hStdOutput = log;
    startup.hStdError = log;

    // Both paths are files, so they cannot end in a directory separator or contain double quotes.
    const auto size = std::to_wstring(width) + L"x" + std::to_wstring(height);
    const auto pixelFormat = (width % 2 || height % 2) ? L"yuv444p" : L"yuv420p";
    auto command = L"\"" + executable + L"\" -hide_banner -loglevel error -nostdin -y"
        L" -f rawvideo -pixel_format rgba -video_size " + size + L" -framerate 30 -i pipe:0"
        L" -an -c:v libx264 -preset fast -b:v 8M -g 30 -pix_fmt " + pixelFormat +
        L" -movflags +faststart -f mp4 \"" + encoder->partial.native() + L"\"";
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(executable.c_str(), command.data(), nullptr, nullptr, TRUE,
                        CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process)) {
        movieSystemError("Cannot start FFmpeg");
    }
    encoder->process.reset(process.hProcess);
    CloseHandle(process.hThread);
    return encoder.release();
}

void pushMovie(void* handle, const unsigned char* pixels, int width, int height) {
    auto& encoder = *static_cast<MovieEncoder*>(handle);
    if (width != encoder.width || height != encoder.height) throw std::runtime_error("Window was resized");

    auto remaining = static_cast<std::size_t>(width) * height * 4;
    while (remaining) {
        const auto chunk = static_cast<DWORD>(std::min<std::size_t>(remaining, 1024 * 1024));
        DWORD written = 0;
        if (!WriteFile(encoder.input.get(), pixels, chunk, &written, nullptr) || !written) {
            throw std::runtime_error("FFmpeg stopped accepting video frames. See ffmpeg.log in the recording folder.");
        }
        remaining -= written;
        pixels += written;
    }
}

void endMovie(void* handle, bool save) {
    std::unique_ptr<MovieEncoder> encoder(static_cast<MovieEncoder*>(handle));
    if (!save) return;

    encoder->input.reset();
    const auto wait = WaitForSingleObject(encoder->process.get(), 30000);
    if (wait == WAIT_FAILED) movieSystemError("Cannot wait for FFmpeg");
    if (wait == WAIT_TIMEOUT) throw std::runtime_error("FFmpeg timed out while finishing the movie. See ffmpeg.log in the recording folder.");
    DWORD code = 0;
    if (!GetExitCodeProcess(encoder->process.get(), &code)) movieSystemError("Cannot read the FFmpeg exit code");
    if (code) throw std::runtime_error("FFmpeg exited with code " + std::to_string(code) + ". See ffmpeg.log in the recording folder.");
    if (!MoveFileW(encoder->partial.c_str(), encoder->output.c_str())) movieSystemError("Cannot rename the completed movie");
    encoder->ownsPartial = false;
    DeleteFileW(encoder->log.c_str());
}
