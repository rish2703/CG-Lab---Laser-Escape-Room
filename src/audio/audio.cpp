// audio.cpp - miniaudio wrapper. This is the ONLY file that defines MINIAUDIO_IMPLEMENTATION
// (the library is a single header; the implementation must be compiled exactly once).
// It is also the slowest file to compile, which is why it lives in its own .cpp.
#include "audio/audio.h"

#ifdef _WIN32
  #ifndef NOMINMAX
  #define NOMINMAX                    // keep windows.h from defining min() and max() macros
  #endif
  #include <windows.h>
#else
  #include <unistd.h>
#endif

// We only need to PLAY .wav files: switch off the parts of miniaudio we do not use.
#define MA_NO_ENCODING
#define MA_NO_GENERATION
#define MA_NO_FLAC
#define MA_NO_MP3
#define MINIAUDIO_IMPLEMENTATION
#ifdef _MSC_VER
  #pragma warning(push, 0)            // third-party code: silence its warnings, not ours
#endif
#include "miniaudio.h"                // third_party/miniaudio.h
#ifdef _MSC_VER
  #pragma warning(pop)
#endif

#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

namespace {

const int POOL = 4;                   // a few copies of each one-shot, so quick repeats can overlap

ma_engine g_engine;
bool      g_engineOk = false;

struct SfxSlot {
    ma_sound voices[POOL];
    bool     loaded[POOL] = { false, false, false, false };
    int      next = 0;                // round robin: which copy plays next
};
SfxSlot  g_sfx[7];                    // indexed by Sfx

ma_sound g_ambient;   bool g_ambientOk = false;
ma_sound g_laser;     bool g_laserOk = false;
bool     g_laserPlaying = false;

// Folder that contains the running executable ("" if unknown).
std::string exeDirectory() {
#ifdef _WIN32
    char buffer[MAX_PATH];
    DWORD n = GetModuleFileNameA(nullptr, buffer, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return "";
    std::string path(buffer, n);
#else
    char buffer[4096];
    ssize_t n = readlink("/proc/self/exe", buffer, sizeof(buffer) - 1);
    if (n <= 0) return "";
    std::string path(buffer, (size_t)n);
#endif
    size_t slash = path.find_last_of("/\\");
    return slash == std::string::npos ? "" : path.substr(0, slash);
}

bool fileExists(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    return f.good();
}

// Finds the folder with the sound files. CMake copies assets/ next to the executable,
// so that is tried first; the others help when running from a different folder.
std::string findSoundFolder() {
    std::string exe = exeDirectory();
    std::vector<std::string> candidates;
    if (!exe.empty()) {
        candidates.push_back(exe + "/assets/sounds");
        candidates.push_back(exe + "/../../assets/sounds");        // build/Release -> project root
    }
    candidates.push_back("assets/sounds");
    for (const std::string& c : candidates)
        if (fileExists(c + "/ambient.wav")) return c;
    return "";
}

// Loads a .wav fully into memory (MA_SOUND_FLAG_DECODE) as a flat, non-3D sound.
bool loadSound(ma_sound& sound, const std::string& path) {
    ma_uint32 flags = MA_SOUND_FLAG_DECODE | MA_SOUND_FLAG_NO_SPATIALIZATION;
    return ma_sound_init_from_file(&g_engine, path.c_str(), flags, nullptr, nullptr, &sound) == MA_SUCCESS;
}

void loadOneShot(Sfx which, const std::string& path, float volume) {
    SfxSlot& slot = g_sfx[(int)which];
    for (int i = 0; i < POOL; ++i) {
        if (loadSound(slot.voices[i], path)) {
            ma_sound_set_volume(&slot.voices[i], volume);
            slot.loaded[i] = true;
        }
    }
}

} // namespace

void audioInit() {
    if (g_engineOk) return;

    // No device (or a broken audio driver) is not an error for the game: we just stay silent.
    if (ma_engine_init(nullptr, &g_engine) != MA_SUCCESS) {
        std::printf("audio: no audio device available, running without sound\n");
        std::fflush(stdout);
        return;
    }
    g_engineOk = true;

    std::string folder = findSoundFolder();
    if (folder.empty()) {
        std::printf("audio: sound files not found (run tools/gen_sounds.py), running without sound\n");
        std::fflush(stdout);
        ma_engine_uninit(&g_engine);
        g_engineOk = false;
        return;
    }

    loadOneShot(Sfx::MirrorClick, folder + "/mirror_click.wav",  0.8f);
    loadOneShot(Sfx::DoorSlide,   folder + "/door_slide.wav",    0.9f);
    loadOneShot(Sfx::Success,     folder + "/success_chime.wav", 0.9f);
    loadOneShot(Sfx::Slide,         folder + "/slide.wav",          0.7f);
    loadOneShot(Sfx::TerminalOpen,  folder + "/terminal_open.wav",  0.8f);
    loadOneShot(Sfx::TerminalWrong, folder + "/terminal_wrong.wav", 0.8f);
    loadOneShot(Sfx::PowerUp,       folder + "/power_up.wav",       0.9f);

    // Ambient hum: starts now and plays for the whole session.
    if (loadSound(g_ambient, folder + "/ambient.wav")) {
        g_ambientOk = true;
        ma_sound_set_looping(&g_ambient, MA_TRUE);
        ma_sound_set_volume(&g_ambient, 0.35f);
        ma_sound_start(&g_ambient);
    }
    // Laser hum: loaded now, started and stopped by audioSetLaserHum.
    if (loadSound(g_laser, folder + "/laser_hum.wav")) {
        g_laserOk = true;
        ma_sound_set_looping(&g_laser, MA_TRUE);
        ma_sound_set_volume(&g_laser, 0.30f);
    }

    ma_device* device = ma_engine_get_device(&g_engine);
    std::printf("audio: ready (%s), sounds from %s\n",
                device ? device->playback.name : "unknown device", folder.c_str());
    std::fflush(stdout);
}

void audioShutdown() {
    if (!g_engineOk) return;
    for (SfxSlot& slot : g_sfx)
        for (int i = 0; i < POOL; ++i)
            if (slot.loaded[i]) { ma_sound_uninit(&slot.voices[i]); slot.loaded[i] = false; }
    if (g_ambientOk) { ma_sound_uninit(&g_ambient); g_ambientOk = false; }
    if (g_laserOk)   { ma_sound_uninit(&g_laser);   g_laserOk = false; }
    g_laserPlaying = false;
    ma_engine_uninit(&g_engine);
    g_engineOk = false;
}

bool audioAvailable() { return g_engineOk; }

void audioPlay(Sfx sfx) {
    if (!g_engineOk) return;
    SfxSlot& slot = g_sfx[(int)sfx];
    for (int tries = 0; tries < POOL; ++tries) {
        int i = slot.next;
        slot.next = (slot.next + 1) % POOL;
        if (!slot.loaded[i]) continue;
        ma_sound_seek_to_pcm_frame(&slot.voices[i], 0);              // restart from the beginning
        ma_sound_start(&slot.voices[i]);
        return;
    }
}

void audioSetLaserHum(bool on) {
    if (!g_engineOk || !g_laserOk) return;
    if (on == g_laserPlaying) return;                                // only act when the value changes: loops never stack
    g_laserPlaying = on;
    if (on) ma_sound_start(&g_laser);
    else    ma_sound_stop(&g_laser);
}
