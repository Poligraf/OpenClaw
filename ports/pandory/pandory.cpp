// Pandory DX additions to OpenClaw: screen placement, cabinet keys, sound device, music, diagnostics.
#include "pandory.h"
#include "pandory_keys.h"

#include <SDL2/SDL_mixer.h>

#include <errno.h>
#include <signal.h>
#include <sys/resource.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
#include <string>
#include <ucontext.h>

#define TSF_IMPLEMENTATION
#include "tsf.h"
#define TML_IMPLEMENTATION
#include "tml.h"

namespace pdx {

// ---------------------------------------------------------------- picture

static float s_factorX = 1.0f, s_factorY = 1.0f;
static int s_offsetX = 0, s_offsetY = 0;
static float s_logicalX = 1.0f, s_logicalY = 1.0f;

void DisplayInit(SDL_Renderer* renderer)
{
    int w = GAME_W, h = GAME_H;
    SDL_GetRendererOutputSize(renderer, &w, &h);

    const char* mode = getenv("OPENCLAW_SCALE");
    const float fit = SDL_min((float)w / GAME_W, (float)h / GAME_H);
    const int whole = SDL_min(w / GAME_W, h / GAME_H);
    const char* chosen = "integer";
    float fx, fy;
    if (mode && !strcmp(mode, "stretch")) {
        chosen = "stretch";
        fx = (float)w / GAME_W;
        fy = (float)h / GAME_H;
    } else if ((mode && !strcmp(mode, "fit")) || whole < 1 ||
               (!mode && GAME_H * whole < h * 0.6f)) {
        chosen = "fit";
        fx = fy = fit;
    } else {
        fx = fy = (float)whole;
    }
    s_factorX = fx;
    s_factorY = fy;
    const int pw = (int)(GAME_W * fx + 0.5f), ph = (int)(GAME_H * fy + 0.5f);
    s_offsetX = (w - pw) / 2;
    s_offsetY = (h - ph) / 2;

    const bool exact = fx == (float)(int)fx && fy == (float)(int)fy;
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, exact ? "0" : "1");

    SDL_RendererInfo info;
    if (SDL_GetRendererInfo(renderer, &info) == 0)
        fprintf(stderr, "Renderer: %s%s%s\n", info.name,
                (info.flags & SDL_RENDERER_ACCELERATED) ? " (accelerated)" : " (software)",
                (info.flags & SDL_RENDERER_PRESENTVSYNC) ? ", vsync" : "");
    fprintf(stderr, "display: %dx%d, game %dx%d, %s %.2fx (%dx%d)\n", w, h, GAME_W, GAME_H, chosen, fx, pw, ph);
}

void SetScale(SDL_Renderer* renderer, float x, float y)
{
    s_logicalX = x;
    s_logicalY = y;
    const float sx = x * s_factorX, sy = y * s_factorY;
    SDL_RenderSetScale(renderer, sx, sy);
    if (s_offsetX || s_offsetY || s_factorX != 1.0f || s_factorY != 1.0f) {
        // SDL takes the viewport in scaled units.
        SDL_Rect vp;
        vp.x = (int)(s_offsetX / sx + 0.5f);
        vp.y = (int)(s_offsetY / sy + 0.5f);
        vp.w = (int)(GAME_W / x + 0.5f);
        vp.h = (int)(GAME_H / y + 0.5f);
        SDL_RenderSetViewport(renderer, &vp);
    }
}

void GetScale(SDL_Renderer*, float* x, float* y)
{
    *x = s_logicalX;
    *y = s_logicalY;
}

// ---------------------------------------------------------------- keys

bool TranslateEvent(SDL_Event& event)
{
    static KeyState state;
    static int keyLog = 0;
    if (event.type == SDL_TEXTINPUT || event.type == SDL_TEXTEDITING) return false;
    if (event.type != SDL_KEYDOWN && event.type != SDL_KEYUP) return true;

    const int in = event.key.keysym.scancode;
    bool quit = false;
    const int out = MapScancode(state, in, event.type == SDL_KEYDOWN, &quit);
    if (event.type == SDL_KEYDOWN && !event.key.repeat && keyLog < 24) {
        ++keyLog;
        fprintf(stderr, "key: scancode %d (%s)%s\n", in, SDL_GetScancodeName((SDL_Scancode)in),
                out > 0 ? ", the game's" : (out == KEY_IGNORE ? ", not used" : ""));
    }
    if (quit) {
        fprintf(stderr, "quit: Start + button 4\n");
        event.type = SDL_QUIT;
        return true;
    }
    if (out == KEY_IGNORE) return false;
    if (out != KEY_UNCHANGED) {
        event.key.keysym.scancode = (SDL_Scancode)out;
        event.key.keysym.sym = SDL_GetKeyFromScancode((SDL_Scancode)out);
    }
    return true;
}

// ---------------------------------------------------------------- sound device

int OpenAudio(int frequency, Uint16 format, int channels, int chunkSize)
{
    int result = -1;
    for (int attempt = 0; attempt < 8; ++attempt) {
        if (attempt == 5) unsetenv("AUDIODEV");  // never set it to an empty string
        result = Mix_OpenAudio(frequency, format, channels, chunkSize);
        if (result == 0) break;
        const char* dev = getenv("AUDIODEV");
        fprintf(stderr, "audio: open failed (AUDIODEV=%s): %s\n", dev ? dev : "(unset)", SDL_GetError());
        SDL_Delay(300);
    }
    if (result != 0) {
        // Keep the game playable, silently.
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        setenv("SDL_AUDIODRIVER", "dummy", 1);
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) == 0) result = Mix_OpenAudio(frequency, format, channels, chunkSize);
        fprintf(stderr, "audio: no sound device, %s\n", result == 0 ? "running silent" : "giving up");
    }
    if (result == 0) {
        int rate = 0, ch = 0;
        Uint16 fmt = 0;
        Mix_QuerySpec(&rate, &fmt, &ch);
        const char* dev = getenv("AUDIODEV");
        fprintf(stderr, "audio: opened, %d Hz, %d channel(s), format 0x%04x, driver %s, AUDIODEV=%s\n",
                rate, ch, fmt, SDL_GetCurrentAudioDriver(), dev ? dev : "(unset)");
    }
    return result;
}

// ---------------------------------------------------------------- music

static tsf* s_synth = NULL;
static tml_message* s_song = NULL;
static tml_message* s_next = NULL;
static double s_songMs = 0.0;
static bool s_loop = false;
static int s_rate = 22050, s_channels = 1;
static float s_gain = 0.7f;

// The synthesiser runs on its own thread and fills a ring buffer; the audio callback only copies from it. Rendering
// in the callback held SDL's audio lock for as long as it took, and every sound effect the game started had to wait.
static const int RING = 4096;  // frames: 186 ms at 22050 Hz
static short s_ring[RING * 2];
static int s_head = 0, s_fill = 0;           // guarded by s_ringLock
static SDL_SpinLock s_ringLock = 0;
static SDL_mutex* s_synthLock = NULL;         // synthesiser and song
static SDL_Thread* s_thread = NULL;
static SDL_atomic_t s_quit, s_held;

static void DropBuffered()  // call with s_synthLock held
{
    SDL_AtomicLock(&s_ringLock);
    s_head = s_fill = 0;
    SDL_AtomicUnlock(&s_ringLock);
}

static void ResetChannels()
{
    tsf_reset(s_synth);
    for (int c = 0; c < 16; ++c) tsf_channel_set_presetnumber(s_synth, c, 0, c == 9);
}

// One block of the song; call with s_synthLock held.
static void RenderBlock(short* out, int block)
{
    memset(out, 0, block * s_channels * sizeof(short));
    for (s_songMs += block * (1000.0 / s_rate); s_next && s_songMs >= s_next->time; s_next = s_next->next) {
        const tml_message* m = s_next;
        switch (m->type) {
            case TML_PROGRAM_CHANGE: tsf_channel_set_presetnumber(s_synth, m->channel, m->program, m->channel == 9); break;
            case TML_NOTE_ON: tsf_channel_note_on(s_synth, m->channel, m->key, m->velocity / 127.0f); break;
            case TML_NOTE_OFF: tsf_channel_note_off(s_synth, m->channel, m->key); break;
            case TML_PITCH_BEND: tsf_channel_set_pitchwheel(s_synth, m->channel, m->pitch_bend); break;
            case TML_CONTROL_CHANGE: tsf_channel_midi_control(s_synth, m->channel, m->control, m->control_value); break;
            default: break;
        }
    }
    tsf_render_short(s_synth, out, block, 0);
    if (!s_next && s_loop) {
        s_next = s_song;
        s_songMs = 0.0;
    }
}

static int Synthesise(void*)
{
    const int BLOCK = 64;
    short block[BLOCK * 2];
    while (!SDL_AtomicGet(&s_quit)) {
        bool made = false;
        SDL_LockMutex(s_synthLock);
        SDL_AtomicLock(&s_ringLock);
        const int fill = s_fill, at = (s_head + s_fill) % RING;
        SDL_AtomicUnlock(&s_ringLock);
        if (s_song && !SDL_AtomicGet(&s_held) && fill + BLOCK <= RING) {
            RenderBlock(block, BLOCK);
            // RING is a multiple of BLOCK and only whole blocks go in, so a block never wraps
            memcpy(s_ring + at * s_channels, block, BLOCK * s_channels * sizeof(short));
            SDL_AtomicLock(&s_ringLock);
            s_fill += BLOCK;
            SDL_AtomicUnlock(&s_ringLock);
            made = true;
        }
        SDL_UnlockMutex(s_synthLock);
        if (!made) SDL_Delay(5);
    }
    return 0;
}

static void Render(void*, Uint8* stream, int bytes)
{
    short* out = (short*)stream;
    int frames = bytes / (2 * s_channels);
    memset(stream, 0, bytes);
    if (SDL_AtomicGet(&s_held)) return;
    SDL_AtomicLock(&s_ringLock);
    while (frames > 0 && s_fill > 0) {
        int n = frames < s_fill ? frames : s_fill;
        if (n > RING - s_head) n = RING - s_head;
        memcpy(out, s_ring + s_head * s_channels, n * s_channels * sizeof(short));
        out += n * s_channels;
        frames -= n;
        s_fill -= n;
        s_head = (s_head + n) % RING;
    }
    SDL_AtomicUnlock(&s_ringLock);
}

static bool LoadSynth()
{
    static bool tried = false;
    if (tried) return s_synth != NULL;
    tried = true;
    Uint16 format = 0;
    if (!Mix_QuerySpec(&s_rate, &format, &s_channels) || format != AUDIO_S16SYS || s_channels > 2) {
        fprintf(stderr, "music: off (unsupported device format)\n");
        return false;
    }
    const char* path = "music.sf2";
    s_synth = tsf_load_filename(path);
    if (!s_synth) {
        fprintf(stderr, "music: off (cannot load %s)\n", path);
        return false;
    }
    if (const char* g = getenv("OPENCLAW_MUSIC_GAIN")) s_gain = (float)atof(g);
    tsf_set_output(s_synth, s_channels == 2 ? TSF_STEREO_INTERLEAVED : TSF_MONO, s_rate, 0.0f);
    tsf_set_max_voices(s_synth, 48);  // preallocated: nothing is allocated in the audio thread
    ResetChannels();
    s_synthLock = SDL_CreateMutex();
    SDL_AtomicSet(&s_quit, 0);
    s_thread = s_synthLock ? SDL_CreateThread(Synthesise, "music", NULL) : NULL;
    if (!s_thread) {
        fprintf(stderr, "music: off (%s)\n", SDL_GetError());
        tsf_close(s_synth);
        s_synth = NULL;
        return false;
    }
    fprintf(stderr, "music: %s loaded, gain %.2f\n", path, s_gain);
    return true;
}

void MusicVolume(int volume)
{
    if (!LoadSynth()) return;
    SDL_LockMutex(s_synthLock);
    tsf_set_volume(s_synth, volume / 128.0f * s_gain);
    SDL_UnlockMutex(s_synthLock);
}

void MusicPlay(const char* midi, size_t size, bool looping, int volume)
{
    if (!LoadSynth()) return;
    tml_message* song = tml_load_memory(midi, (int)size);
    if (!song) fprintf(stderr, "music: cannot read a song of %u bytes\n", (unsigned)size);
    SDL_LockMutex(s_synthLock);
    tml_message* old = s_song;
    s_song = s_next = song;
    s_songMs = 0.0;
    s_loop = looping;
    SDL_AtomicSet(&s_held, volume < 0);
    DropBuffered();
    ResetChannels();
    if (volume >= 0) tsf_set_volume(s_synth, volume / 128.0f * s_gain);
    SDL_UnlockMutex(s_synthLock);
    tml_free(old);
    Mix_HookMusic(Render, NULL);
    if (song) fprintf(stderr, "music: song of %u bytes%s\n", (unsigned)size, looping ? ", looping" : "");
}

void MusicPause(bool paused)
{
    SDL_AtomicSet(&s_held, paused);
}

void MusicStop()
{
    if (!s_synth) return;
    SDL_LockMutex(s_synthLock);
    tml_message* old = s_song;
    s_song = s_next = NULL;
    DropBuffered();
    ResetChannels();
    SDL_UnlockMutex(s_synthLock);
    tml_free(old);
}

void MusicShutdown()
{
    Mix_HookMusic(NULL, NULL);
    MusicStop();
    if (s_thread) {
        SDL_AtomicSet(&s_quit, 1);
        SDL_WaitThread(s_thread, NULL);
        s_thread = NULL;
    }
    if (s_synth) tsf_close(s_synth);
    s_synth = NULL;
}

// ---------------------------------------------------------------- saves

// A checkpoint writes SAVES.XML to the card. On the game thread that stopped the game until the card was done.
static SDL_Thread* s_saver = NULL;
struct SaveJob { std::string path, text; };

static int WriteSave(void* arg)
{
    SaveJob* job = static_cast<SaveJob*>(arg);
    const double start = NowMs();
    const std::string tmp = job->path + ".tmp";
    FILE* f = fopen(tmp.c_str(), "w");
    bool ok = f && fwrite(job->text.data(), 1, job->text.size(), f) == job->text.size();
    if (f && fclose(f) != 0) ok = false;
    ok = ok && rename(tmp.c_str(), job->path.c_str()) == 0;
    fprintf(stderr, "save: %s %s in %.0f ms (in the background)\n", job->path.c_str(),
            ok ? "written" : "NOT written", NowMs() - start);
    delete job;
    return 0;
}

void SaveFlush()
{
    if (s_saver) SDL_WaitThread(s_saver, NULL);
    s_saver = NULL;
}

void SaveInBackground(const std::string& path, const std::string& text)
{
    static bool registered = false;
    if (!registered) { atexit(SaveFlush); registered = true; }
    SaveFlush();
    SaveJob* job = new SaveJob;
    job->path = path;
    job->text = text;
    s_saver = SDL_CreateThread(WriteSave, "save", job);
    if (!s_saver) WriteSave(job);
}

// ---------------------------------------------------------------- profile

double NowMs()
{
    timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000.0 + t.tv_nsec / 1e6;
}

static bool Profiling()
{
    static const bool on = getenv("OPENCLAW_PROFILE") && atoi(getenv("OPENCLAW_PROFILE"));
    return on;
}

static double s_presentMs = 0.0;

void Present(SDL_Renderer* renderer)
{
    const double start = NowMs();
    SDL_RenderPresent(renderer);
    s_presentMs += NowMs() - start;
}

static int ResidentKB()
{
    char line[128];
    int kb = 0;
    if (FILE* f = fopen("/proc/self/status", "r")) {
        while (fgets(line, sizeof line, f))
            if (!strncmp(line, "VmRSS:", 6)) kb = atoi(line + 6);
        fclose(f);
    }
    return kb;
}

// Frame pacing. The device's SDL reports vsync but does not wait for the screen: the game ran at 60-105 fps on the
// 60 Hz panel and pictures were dropped unevenly. Start every frame 1/60 s after the previous one.
void FramePace()
{
    static int fps = -1;
    static struct timespec next;
    if (fps < 0) {
        const char* e = getenv("OPENCLAW_FPS");
        fps = e && *e ? atoi(e) : 60;  // 0 = not paced
        if (fps < 0 || fps > 240) fps = 60;
        clock_gettime(CLOCK_MONOTONIC, &next);
    }
    if (fps == 0) return;
    next.tv_nsec += 1000000000L / fps;
    if (next.tv_nsec >= 1000000000L) { next.tv_nsec -= 1000000000L; ++next.tv_sec; }
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    const double ahead = (next.tv_sec - now.tv_sec) * 1000.0 + (next.tv_nsec - now.tv_nsec) / 1e6;
    if (ahead <= 0) {  // late: no catching up with a burst of short frames
        if (ahead < -1000.0 / fps) next = now;
        return;
    }
    while (clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, NULL) == EINTR) {}
}

static double s_costMs[COSTS];
static int s_costCount[COSTS];

static std::string s_loaded;  // the first few things this frame read

CostTimer::CostTimer(Cost what, const char* name) : m_what(what), m_name(name ? name : ""), m_start(NowMs()) {}
CostTimer::~CostTimer()
{
    const double ms = NowMs() - m_start;
    s_costMs[m_what] += ms;
    if (!m_name.empty() && s_costCount[m_what] < 4) {
        char item[128];
        snprintf(item, sizeof item, " %s=%.0f", m_name.c_str(), ms);
        s_loaded += item;
    }
    ++s_costCount[m_what];
}

static void SlowFrame(const char* what, double total, double updateMs, double renderMs, double presentMs, long faults)
{
    fprintf(stderr, "%s: %.0f ms | game %.0f picture %.0f present %.0f | data loaded %d (%.0f ms), "
            "sounds started %d (%.0f ms), disk page faults %ld%s%s\n",
            what, total, updateMs, renderMs, presentMs, s_costCount[COST_LOAD], s_costMs[COST_LOAD],
            s_costCount[COST_SOUND], s_costMs[COST_SOUND], faults,
            s_loaded.empty() ? "" : " |", s_loaded.c_str());
}

static void ClearCosts()
{
    memset(s_costMs, 0, sizeof s_costMs);
    memset(s_costCount, 0, sizeof s_costCount);
    s_loaded.clear();
}

void ProfileFrame(double updateMs, double renderMs, bool ignore)
{
    static int frames = 0;
    static double update = 0, render = 0, present = 0, start = 0, previous = 0, worst = 0;
    static int late = 0;
    const double p = s_presentMs;
    s_presentMs = 0.0;
    if (!Profiling()) return;
    struct rusage usage;
    getrusage(RUSAGE_SELF, &usage);
    static long lastFaults = 0;
    const long faults = usage.ru_majflt - lastFaults;
    lastFaults = usage.ru_majflt;
    if (ignore || updateMs + renderMs > 100.0) {  // pauses, menus, loading
        if (!ignore) SlowFrame("stall", updateMs + renderMs, updateMs, renderMs - p, p, faults);
        frames = late = 0;
        update = render = present = worst = previous = 0;
        ClearCosts();
        return;
    }
    const double now = NowMs();
    if (frames == 0) start = now;
    if (previous > 0) {  // from one picture to the next, everything included
        if (now - previous > worst) worst = now - previous;
        if (now - previous > 20.0) ++late;
        static int reported = 0;  // not a line for every frame of a slow stretch
        if (now - previous > 40.0 && reported < 200) {
            ++reported;
            SlowFrame("slow", now - previous, updateMs, renderMs - p, p, faults);
        }
    }
    ClearCosts();
    previous = now;
    ++frames;
    update += updateMs;
    render += renderMs - p;
    present += p;
    if (frames >= 120) {
        const double elapsed = NowMs() - start;
        fprintf(stderr, "profile: %.1f fps | game %.1f picture %.1f present %.1f ms a frame | worst %.0f ms, %d late | %d MB resident\n",
                elapsed > 0 ? (frames - 1) * 1000.0 / elapsed : 0.0,
                update / frames, render / frames, present / frames, worst, late, ResidentKB() / 1024);
        frames = late = 0;
        update = render = present = worst = 0;
    }
}

// ---------------------------------------------------------------- start-up and crash note

static void Say(const char* s) { ssize_t n = write(2, s, strlen(s)); (void)n; }

static void SayHex(const char* label, unsigned long v)
{
    char buf[11] = "0x00000000";
    for (int i = 9; i > 1; --i, v >>= 4) buf[i] = "0123456789abcdef"[v & 15];
    Say(label);
    Say(buf);
}

static void Crash(int sig, siginfo_t* info, void* context)
{
    SayHex("\n=== crash: signal ", sig);
    SayHex(" address ", (unsigned long)info->si_addr);
#ifdef __arm__
    const mcontext_t& m = static_cast<ucontext_t*>(context)->uc_mcontext;
    SayHex("\npc ", m.arm_pc);
    SayHex(" lr ", m.arm_lr);
    SayHex(" sp ", m.arm_sp);
    SayHex(" r0 ", m.arm_r0);
    SayHex(" r1 ", m.arm_r1);
    SayHex(" r2 ", m.arm_r2);
    SayHex(" r3 ", m.arm_r3);
#else
    (void)context;
#endif
    Say("\n--- maps\n");
    char buf[512];
    int fd = open("/proc/self/maps", O_RDONLY);
    if (fd >= 0) {
        ssize_t n;
        while ((n = read(fd, buf, sizeof buf)) > 0)
            if (write(2, buf, n) != n) break;
        close(fd);
    }
    raise(sig);  // SA_RESETHAND: the default action now
}

void Startup()
{
    static char altStack[65536];
    stack_t ss;
    memset(&ss, 0, sizeof ss);
    ss.ss_sp = altStack;
    ss.ss_size = sizeof altStack;
    sigaltstack(&ss, NULL);
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = Crash;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_RESETHAND | SA_NODEFER;
    const int signals[] = { SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT };
    for (int s : signals) sigaction(s, &sa, NULL);

    // The device's SDL asserts on a bad argument and then waits for an answer on the console, which a
    // cabinet cannot give: log it (SDL prints it) and carry on, as desktop SDL does.
    setenv("SDL_ASSERT", "always_ignore", 1);

    fprintf(stderr, "OpenClaw for Pandory DX (%s)\n", PANDORY_VERSION);
    fprintf(stderr, "frame skip: none (the game moves by elapsed time, so a slow frame does not slow it down)\n");
    fprintf(stderr, "frame pacing: 60 fps (OPENCLAW_FPS changes it, 0 = off)\n");
    fprintf(stderr, "profile: %s\n", Profiling() ? "on" : "off (set OPENCLAW_PROFILE=1 in the launcher)");
}

// ---------------------------------------------------------------- test hooks (PC builds only)

#ifdef OPENCLAW_TEST
// OPENCLAW_TEST_KEYS="frame:scancode:d;frame:scancode:u;..." with CABINET scancodes (before mapping).
void TestPushKeys(unsigned frame)
{
    const char* p = getenv("OPENCLAW_TEST_KEYS");
    while (p && *p) {
        unsigned f = 0;
        int sc = 0;
        char what = 0;
        if (sscanf(p, "%u:%d:%c", &f, &sc, &what) == 3 && f == frame) {
            SDL_Event e;
            memset(&e, 0, sizeof e);
            e.type = what == 'd' ? SDL_KEYDOWN : SDL_KEYUP;
            e.key.state = what == 'd' ? SDL_PRESSED : SDL_RELEASED;
            e.key.keysym.scancode = (SDL_Scancode)sc;
            e.key.keysym.sym = SDL_GetKeyFromScancode((SDL_Scancode)sc);
            SDL_PushEvent(&e);
        }
        p = strchr(p, ';');
        if (p) ++p;
    }
}

bool TestExitFrame(unsigned frame)
{
    const char* p = getenv("OPENCLAW_TEST_FRAMES");
    return p && frame >= (unsigned)atoi(p);
}
#endif

}  // namespace pdx
