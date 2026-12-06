#include "audio.hpp"
#include "storage.hpp"

#include <algorithm>
#include <filesystem>
#include <utility>

namespace {

using namespace boo;

bool pressed(int a, int b) { return IsKeyPressed(a) || IsKeyPressed(b); }
bool held(int a, int b) { return IsKeyDown(a) || IsKeyDown(b); }
bool released(int a, int b) { return IsKeyReleased(a) || IsKeyReleased(b); }

class Adventure {
public:
    explicit Adventure(const std::filesystem::path& assets) : profile(loadProfile(path)), art(assets), audio(assets) {
        canvas=LoadRenderTexture(ViewWidth,ViewHeight);
        SetTextureFilter(canvas.texture,TEXTURE_FILTER_BILINEAR);
        if (profile.options.fullscreen) ToggleBorderlessWindowed();
    }

    ~Adventure() { UnloadRenderTexture(canvas); }

    void run() {
        while (!quit && !WindowShouldClose()) {
            const float dt=std::min(GetFrameTime(),0.1f);
            uiTime+=dt;
            audio.update(profile.options.volume);
            if (IsKeyPressed(KEY_F11)) {
                fullscreen();
                save();
            }
            if (screen==Screen::Play && pressed(KEY_ESCAPE,KEY_P)) switchTo(Screen::Pause);
            else if (screen==Screen::Play) play(dt);
            else menu();
            draw();
        }
    }

private:
    const std::filesystem::path path=profilePath();
    Profile profile;
    Renderer art;
    Audio audio;
    Game game;
    RenderTexture2D canvas{};
    Screen screen{Screen::Title}, returnTo{Screen::Title};
    int cursor{}, previousCursor{};
    bool quit{}, confirming{};
    float uiTime{}, accumulator{};
    Input pending{};

    void save() {
        if(!saveProfile(path,profile)) TraceLog(LOG_WARNING,"Could not save Boo Moon Door profile");
    }

    void fullscreen() {
        ToggleBorderlessWindowed();
        profile.options.fullscreen=IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE);
    }

    void switchTo(Screen next) {
        screen=next;
        cursor=0;
        accumulator=0;
        pending={};
    }

    void begin(bool resume) {
        game=Game(resume ? profile.run : Progress{});
        profile.hasRun=true;
        profile.run=game.saved;
        save();
        art.clearEffects();
        switchTo(Screen::Play);
    }

    void play(float dt) {
        pending.move=static_cast<float>(held(KEY_D,KEY_RIGHT))-static_cast<float>(held(KEY_A,KEY_LEFT));
        pending.climb=static_cast<float>(held(KEY_S,KEY_DOWN))-static_cast<float>(held(KEY_W,KEY_UP));
        pending.fire=held(KEY_F,KEY_C);
        pending.jump|=pressed(KEY_SPACE,KEY_Z);
        pending.releaseJump|=released(KEY_SPACE,KEY_Z);
        pending.dash|=pressed(KEY_LEFT_SHIFT,KEY_X);
        pending.interact|=pressed(KEY_E,KEY_UP);
        pending.restart|=IsKeyPressed(KEY_R);
        accumulator+=dt;
        while(accumulator>=Tick) {
            const int oldDeaths=game.progress.deaths;
            game.update(pending);
            const auto events=game.takeEvents();
            if(game.progress.deaths!=oldDeaths) art.clearEffects();
            art.react(game,events);
            audio.react(events);
            art.update(Tick);
            if(game.won) {
                profile.hasRun=false;
                profile.run={};
                save();
                switchTo(Screen::Ending);
                return;
            }
            if(game.saved!=profile.run) {
                profile.run=game.saved;
                save();
            }
            accumulator-=Tick;
            pending.jump=pending.releaseJump=pending.dash=pending.interact=pending.restart=false;
        }
    }

    int menuSize() const {
        if(confirming || screen==Screen::Ending) return 2;
        if(screen==Screen::Title) return profile.hasRun ? 5 : 4;
        if(screen==Screen::Pause) return 5;
        if(screen==Screen::Settings) return 4;
        return 1;
    }

    void openHelp(Screen next) {
        returnTo=screen;
        previousCursor=cursor;
        switchTo(next);
    }

    void backToMenu() {
        switchTo(returnTo);
        cursor=previousCursor;
    }

    void menu() {
        if (pressed(KEY_ESCAPE,KEY_P)) {
            if (confirming) {
                confirming=false;
                cursor=1;
            } else if (screen==Screen::Pause) switchTo(Screen::Play);
            else if (screen==Screen::Settings || screen==Screen::Controls) backToMenu();
            else if (screen==Screen::Ending) switchTo(Screen::Title);
            return;
        }
        const int offset=static_cast<int>(pressed(KEY_S,KEY_DOWN))-static_cast<int>(pressed(KEY_W,KEY_UP));
        const int count=menuSize();
        if (offset && count>1) {
            cursor=(cursor+offset+count)%count;
            audio.select();
        }
        const int adjust=static_cast<int>(IsKeyPressed(KEY_RIGHT))-static_cast<int>(IsKeyPressed(KEY_LEFT));
        const bool accept=pressed(KEY_ENTER,KEY_SPACE);
        if (!accept && !(screen==Screen::Settings && adjust && cursor<3)) return;
        audio.select();
        if (confirming) {
            confirming=false;
            if(cursor==1) begin(false);
            else cursor=1;
            return;
        }

        switch(screen) {
        case Screen::Title: {
            const int item=cursor+(profile.hasRun ? 0 : 1);
            switch(item) {
            case 0: begin(true); break;
            case 1:
                if(profile.hasRun) {
                    cursor=0;
                    confirming=true;
                } else begin(false);
                break;
            case 2: openHelp(Screen::Controls); break;
            case 3: openHelp(Screen::Settings); break;
            case 4: quit=true; break;
            }
            break;
        }
        case Screen::Pause:
            switch(cursor) {
            case 0: switchTo(Screen::Play); break;
            case 1:
                game.reload();
                profile.run=game.saved;
                save();
                art.clearEffects();
                switchTo(Screen::Play);
                break;
            case 2: openHelp(Screen::Controls); break;
            case 3: openHelp(Screen::Settings); break;
            case 4: switchTo(Screen::Title); break;
            }
            break;
        case Screen::Settings:
            if (cursor==3) {
                backToMenu();
                break;
            }
            if (cursor==0) {
                int amount=adjust ? adjust : 1;
                profile.options.volume=std::clamp(profile.options.volume+amount,0,10);
            } else if(cursor==1) profile.options.shake=!profile.options.shake;
            else fullscreen();
            save();
            break;
        case Screen::Controls:
            backToMenu();
            break;
        case Screen::Ending:
            if(cursor==0) begin(false);
            else switchTo(Screen::Title);
            break;
        case Screen::Play:
            break;
        }
    }

    void draw() {
        BeginTextureMode(canvas);
        if(screen==Screen::Play || screen==Screen::Pause) art.drawWorld(game,profile.options.shake);
        if(screen!=Screen::Play) art.drawMenu(screen,cursor,profile.hasRun,profile.options,game,confirming,uiTime);
        EndTextureMode();
        const float scale=std::min(static_cast<float>(GetScreenWidth())/ViewWidth,static_cast<float>(GetScreenHeight())/ViewHeight);
        const float w=ViewWidth*scale, h=ViewHeight*scale;
        BeginDrawing();
        ClearBackground(BLACK);
        DrawTexturePro(canvas.texture,{0,0,ViewWidth,-ViewHeight},
                       {(GetScreenWidth()-w)/2,(GetScreenHeight()-h)/2,w,h},{},0,WHITE);
        EndDrawing();
    }
};

} // namespace

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1280,720,"Boo and the Moon Door");
    if(!IsWindowReady()) return 1;
    SetExitKey(KEY_NULL);
    SetWindowMinSize(640,360);
    SetTargetFPS(120);
    const auto assets=std::filesystem::path(GetApplicationDirectory())/"assets";
    {
        Adventure adventure(assets);
        adventure.run();
    }
    CloseWindow();
    return 0;
}
