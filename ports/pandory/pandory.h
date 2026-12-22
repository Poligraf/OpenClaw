// Pandory DX additions to OpenClaw (built only with -DPANDORY=ON).
#ifndef PANDORY_H
#define PANDORY_H

#include <SDL2/SDL.h>
#include <stddef.h>
#include <string>

namespace pdx {

// Picture: the game always draws 640x480; the GPU places (and, if asked, scales) it on the screen.
const int GAME_W = 640, GAME_H = 480;
void DisplayInit(SDL_Renderer* renderer);
// SDL_RenderSetScale / SDL_RenderGetScale with the screen placement applied on top.
void SetScale(SDL_Renderer* renderer, float x, float y);
void GetScale(SDL_Renderer* renderer, float* x, float* y);

// Cabinet keys. Returns false if the event must not reach the game.
bool TranslateEvent(SDL_Event& event);

// Sound. Returns 0 on success, like Mix_OpenAudio.
int OpenAudio(int frequency, Uint16 format, int channels, int chunkSize);

// Music: the game's MIDI played by a built-in synthesiser. volume is 0..128, -1 = start paused.
void MusicPlay(const char* midi, size_t size, bool looping, int volume);
void MusicPause(bool paused);
void MusicStop();
void MusicVolume(int volume);
void MusicShutdown();

// profile: line (OPENCLAW_PROFILE=1).
void ProfileFrame(double updateMs, double renderMs, bool ignore);
void Present(SDL_Renderer* renderer);
void FramePace();  // end of a frame: 60 a second
double NowMs();

// SAVES.XML is written on a thread of its own.
void SaveInBackground(const std::string& path, const std::string& text);
void SaveFlush();

// For the slow: line. Put a CostTimer around work that can hold up a frame.
enum Cost { COST_LOAD, COST_SOUND, COSTS };
class CostTimer {
public:
    explicit CostTimer(Cost what, const char* name = NULL);
    ~CostTimer();
private:
    Cost m_what;
    std::string m_name;  // a copy: callers pass the c_str() of a temporary
    double m_start;
};

void Startup();  // crash note and the start-up log lines

#ifdef OPENCLAW_TEST
void TestPushKeys(unsigned frame);
bool TestExitFrame(unsigned frame);
#endif

}  // namespace pdx
#endif
