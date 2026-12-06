#include "render.hpp"

#include <algorithm>
#include <bit>
#include <cmath>

namespace boo {
namespace {

constexpr float Pi = 3.14159265359f;
constexpr Color Deep{15, 21, 34, 255};
constexpr Color WhiteSand{255, 252, 228, 255};

struct Palette {
    Color stone, shadow, edge, accent, fog;
};

constexpr Palette palettes[] = {
    {{39,57,72,255}, {14,24,36,255}, {102,162,155,255}, {164,223,176,255}, {20,43,64,255}},
    {{70,46,43,255}, {28,22,30,255}, {177,111,65,255}, {254,174,91,255}, {39,30,35,255}},
    {{74,40,51,255}, {27,19,29,255}, {180,103,104,255}, {255,143,111,255}, {53,24,39,255}}
};

float hash(int n) {
    auto h = static_cast<unsigned>(n) * 747796405u + 2891336453u;
    h = ((h >> ((h >> 28u) + 4u)) ^ h) * 277803737u;
    return static_cast<float>(((h >> 22u) ^ h) & 1023u) / 1023.0f;
}

Vector2 point(float x, float y) { return {x, y}; }
Rectangle rect(Box box) { return {box.x, box.y, box.w, box.h}; }

void line(float x1, float y1, float x2, float y2, float thick, Color color) {
    DrawLineEx({x1,y1}, {x2,y2}, thick, color);
}

void tri(Vector2 a, Vector2 b, Vector2 c, Color color) {
    if ((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x) > 0) std::swap(b, c);
    DrawTriangle(a, b, c, color);
}

void diamond(float x, float y, float width, float height, Color color) {
    tri({x,y-height},{x-width,y},{x,y+height},color);
    tri({x,y-height},{x,y+height},{x+width,y},color);
}

void ellipse(float x, float y, float w, float h, Color color) {
    DrawEllipse(static_cast<int>(x), static_cast<int>(y), w, h, color);
}

void halo(float x, float y, float radius, Color color, float alpha = 0.4f) {
    DrawCircleGradient(static_cast<int>(x), static_cast<int>(y), radius, Fade(color,alpha), Fade(color,0));
}

void arch(float x, float feet, float width, float height, Color rim, Color inside) {
    const float crown = feet - height + width / 2;
    ellipse(x, crown, width / 2, width / 2, rim);
    DrawRectangleRec({x-width/2,crown,width,feet-crown}, rim);
    ellipse(x, crown + 1, width / 2 - 5, width / 2 - 5, inside);
    DrawRectangleRec({x-width/2+5,crown,width-10,feet-crown-4}, inside);
}

void drawDoor(Vec pos, Color color, bool active, bool portal, float time) {
    if (active) halo(pos.x, pos.y - 53, 95, color, 0.25f);
    const float width = portal ? 57.0f : 74.0f;
    const float height = portal ? 84.0f : 111.0f;
    arch(pos.x, pos.y, width + 10, height + 6, Deep, Ink);
    arch(pos.x, pos.y, width, height, active ? color : Color{126,113,106,255}, Deep);
    const auto fill = active ? ColorAlpha(color,0.22f) : Color{52,47,59,255};
    arch(pos.x, pos.y - 3, width - 14, height - 10, Fade(color,0.4f), fill);
    const float cy = pos.y - height * 0.52f;
    if (active) {
        halo(pos.x, cy, 31, color, 0.35f);
        for (int i = 0; i < 5; ++i) {
            const float angle = time * (0.55f + i * 0.07f) + i * 1.26f;
            DrawCircleV({pos.x + std::cos(angle) * (13 + i * 1.5f), cy + std::sin(angle) * 22}, 1.5f, color);
        }
    }
    diamond(pos.x, cy, 9, 14, active ? color : Mist);
    diamond(pos.x, cy, 4, 7, active ? WhiteSand : Deep);
    line(pos.x-width/2-6,pos.y-3,pos.x+width/2+6,pos.y-3,4,active ? color : Mist);
}

void drawLantern(float x, float y, Color light, bool active, float time) {
    if (active) halo(x,y,49 + std::sin(time*3.1f)*5, light,0.39f);
    DrawCircleLines(static_cast<int>(x),static_cast<int>(y-13),4.5f,light);
    DrawRectangleRec({x-8,y-9,16,20}, Ink);
    DrawRectangleLinesEx({x-7,y-8,14,18}, 1.5f, light);
    DrawRectangleRec({x-5,y-6,10,13}, active ? light : Fade(light,0.16f));
    line(x-10,y+11,x+10,y+11,2.5f,light);
    line(x,y-8,x,y+9,1.6f,Ink);
}

void masonry(Box platform, const Palette& palette, int stage) {
    const auto r = rect(platform);
    DrawRectangleGradientEx(r, palette.stone, palette.shadow, palette.stone, palette.shadow);
    for (int row = 0; row < static_cast<int>(platform.h / 24) + 1; ++row) {
        const float y = r.y + 5.0f + row * 24;
        if (y + 5 >= r.y + r.height) break;
        if (row > 0) line(r.x,y,r.x+r.width,y,1.4f, Fade(Ink,0.66f));
        for (int i = 0; (i * 49 + 12) < r.width; ++i) {
            const float x = r.x + i * 49 + (row % 2 == 0 ? 11 : 30);
            const float z = hash(static_cast<int>(platform.x) + i * 11 + row * 141);
            if (x + 4 >= r.x + r.width) continue;
            line(x,y+1,x+z*3,std::min(y+23,r.y+r.height),1.25f,Fade(Ink,0.65f));
            line(x+5,y+3,std::min(x+23*z+5,r.x+r.width),y+3,1.05f,Fade(palette.edge,0.27f));
            if (row == 0 && stage == 0 && z > 0.48f) {
                line(x+3,r.y,x+1,r.y-3-10*z,1.4f,palette.edge);
                line(x+4,r.y,x+8,r.y-5-5*z,1.1f,palette.accent);
            }
            if (stage == 1 && row == 0) DrawCircleV({x,y+4}, 2.5f, palette.accent);
        }
    }
    line(r.x,r.y+1,r.x+r.width,r.y+1,3,palette.edge);
    line(r.x+3,r.y+4,r.x+r.width-3,r.y+4,1,Fade(palette.accent,0.46f));
    line(r.x,r.y+r.height-1,r.x+r.width,r.y+r.height-1,2,Fade(Ink,0.8f));
}

void courier(const Player& player, float time) {
    const float face = static_cast<float>(player.facing);
    const float x = center(player.box).x;
    const float feet = player.box.y + player.box.h;
    const bool running = player.grounded && std::abs(player.velocity.x) > 30.0f;
    const float gait = running ? std::sin(time * 23.5f) * 6.2f : 1.1f;
    const float bob = running ? std::abs(std::sin(time * 23.5f)) * -2.8f : std::sin(time * 4.0f);
    const float y = feet - 40 + bob;
    const Color coat{221,139,69,255};
    const Color hood{63,138,141,255};
    const Color stitching{144,205,188,255};
    if (player.grounded) ellipse(x,feet+1,20,4,Fade(Ink,0.64f));
    if (player.dashTime > 0) {
        for (int i=1;i<=5;++i) {
            ellipse(x-face*i*12,y+15,24-i*2.6f,15.0f-i,Fade(Aqua,0.23f-i*0.035f));
        }
    }
    if (player.invulnerable > 0 && static_cast<int>(player.invulnerable * 13.0f) % 2 == 1) {
        halo(x,y+11,37,Coral,0.55f);
    }
    line(x-7,y+24,x-7+gait,feet-2,6,Deep);
    line(x+7,y+24,x+7-gait,feet-2,6,Deep);
    ellipse(x-7+gait+1.9f*face,feet-2,5.4f,3.4f,Ink);
    ellipse(x+7-gait+1.9f*face,feet-2,5.4f,3.4f,Ink);
    tri({x-10,y+4},{x-15,y+27},{x+14,y+27},Deep);
    tri({x-8,y+4},{x-12,y+24},{x+11,y+24},coat);
    tri({x-6,y+4},{x+9,y+3},{x+11,y+24},coat);
    line(x-10,y+22,x+11,y+22,1.4f,Gold);
    const float ribbon = std::sin(time * 10.0f) * (running ? 4.0f : 1.7f);
    DrawSplineSegmentBezierCubic({x,y+9},{x-face*15,y+6},{x-face*24,y+12},{x-face*37,y+8+ribbon},4.4f,Color{233,115,89,255});
    ellipse(x,y,17,17.5f,Deep);
    ellipse(x,y-1,14.5f,15.1f,hood);
    tri({x-face*4,y-12},{x-face*17,y-27},{x-face*13,y-5},Deep);
    tri({x-face*5,y-11},{x-face*15,y-23},{x-face*11,y-6},hood);
    line(x-face*12,y-9,x-face*8,y-13,1.4f,stitching);
    ellipse(x+face*5,y+1,9.7f,10.6f,Deep);
    ellipse(x+face*6,y+1,7.7f,8.5f,Color{248,215,163,255});
    DrawCircleV({x+face*9,y},1.8f,Ink);
    DrawCircleV({x+face*3,y},1.3f,Ink);
    line(x+face*1,y+13,x+face*17,y+17,4.5f,Deep);
    drawLantern(x+face*21,y+23+gait*0.28f,Gold,true,time);
}

void minion(const Minion& m, bool ranged, float time) {
    const Vec pos = center(m.box);
    const float foot = m.box.y + m.box.h;
    const float walk = std::sin(time * 17 + m.box.x) * 2.2f;
    const Color shell = ranged ? Color{158,103,171,255} : Color{167,132,87,255};
    ellipse(pos.x,foot,23,4,Fade(Ink,0.73f));
    for (int i = -1; i <= 1; ++i) {
        line(pos.x+i*12,foot-11,pos.x+i*15,foot-3+walk*(i+1)*0.47f,3,Gold);
    }
    ellipse(pos.x,foot-16,22,15,Ink);
    ellipse(pos.x-m.facing*5,foot-19,15,11,shell);
    line(pos.x-14,foot-22,pos.x+3,foot-24,2.1f,Fade(WhiteSand,0.66f));
    line(pos.x+m.facing*11,foot-22,pos.x+m.facing*19,foot-36,2.1f,Gold);
    halo(pos.x + m.facing*12,foot-17,16,ranged ? Coral : Gold,0.38f);
    ellipse(pos.x+m.facing*12,foot-17,5,4,ranged ? Coral : Gold);
    DrawCircleV({pos.x+m.facing*14,foot-18},1.5f,Ink);
    if (m.hp < 2) line(pos.x-7,foot-40,pos.x+7,foot-40,2.3f,Coral);
}

void drawDragon(const Game& game) {
    if (game.dragon.hp <= 0) return;
    const Box b = game.dragonBody();
    const Vec core = center(game.dragonCore());
    const float sway = std::sin(game.time*3.7f)*15;
    const Color outline{31,20,34,255};
    const Color scale = game.dragon.flash > 0 ? Color{246,168,138,255} : Color{122,67,95,255};
    const Color wing{97,48,74,255};
    const Color rib{202,110,112,255};
    const auto p = [&](float x,float y){return point(b.x+x,b.y+y);};
    ellipse(b.x+89,610,119,10,Fade(Ink,0.74f));
    DrawSplineSegmentBezierCubic(p(109,113),p(208,172),p(253,58),p(198,72),19,outline);
    DrawSplineSegmentBezierCubic(p(109,113),p(208,172),p(253,58),p(198,72),9,scale);
    tri(p(197,72),p(219,57),p(203,86),rib);
    const auto tip = p(197,-99+sway);
    tri(p(110,50),p(58,-50+sway*0.4f),tip,outline);
    tri(p(110,50),tip,p(202,-14+sway),outline);
    tri(p(110,50),p(202,-14+sway),p(223,26),outline);
    tri(p(112,39),p(66,-43+sway*0.4f),p(188,-85+sway),wing);
    tri(p(112,39),p(188,-85+sway),p(193,-15+sway),wing);
    tri(p(112,39),p(193,-15+sway),p(210,22),wing);
    for (const auto end : {p(66,-43+sway*0.4f),p(188,-85+sway),p(193,-15+sway),p(210,22)}) {
        DrawLineEx(p(109,45),end,2.7f,rib);
    }
    ellipse(b.x+97,b.y+85,72,48,outline);
    ellipse(b.x+95,b.y+82,65,40,scale);
    ellipse(b.x+85,b.y+107,44,16,Color{189,103,93,255});
    for(int i=0;i<6;++i) {
        line(b.x+53+i*12.0f,b.y+103,b.x+57+i*12.0f,b.y+118,1.5f,Fade(outline,0.8f));
    }
    DrawSplineSegmentBezierCubic(p(79,80),p(47,54),p(56,18),p(12,12),56,outline);
    DrawSplineSegmentBezierCubic(p(79,80),p(47,54),p(56,18),p(12,12),45,scale);
    tri(p(3,6),p(1,-39),p(27,1),outline);
    tri(p(21,3),p(34,-34),p(45,11),outline);
    line(b.x+3,b.y-31,b.x+12,b.y-15,4,Gold);
    line(b.x+34,b.y-27,b.x+29,b.y-8,4,Gold);
    ellipse(b.x-8,b.y+12,41,26,outline);
    ellipse(b.x-8,b.y+9,36,20,scale);
    ellipse(b.x-34,b.y+18,22,10,outline);
    line(b.x-44,b.y+17,b.x-2,b.y+21,2.5f,Gold);
    tri(p(-40,21),p(-33,21),p(-36,28),WhiteSand);
    tri(p(-24,22),p(-17,22),p(-21,30),WhiteSand);
    halo(b.x-17,b.y+4,17,Gold,0.38f);
    ellipse(b.x-17,b.y+4,6,4,Gold);
    ellipse(b.x-19,b.y+4,1.6f,3.3f,Ink);
    const float pulse = 1.0f + 0.14f*std::sin(game.time*8.7f);
    halo(core.x,core.y,66*pulse,Coral,0.56f);
    diamond(core.x,core.y,24*pulse,30*pulse,outline);
    diamond(core.x,core.y,19*pulse,25*pulse,Coral);
    diamond(core.x,core.y,10*pulse,15*pulse,Gold);
    diamond(core.x,core.y-2,4,7,WhiteSand);

    if (!game.dragon.warning) return;
    const float blink = 0.27f + 0.38f * (1.0f - game.dragon.clock / 0.73f);
    if (game.dragon.attack == Attack::Fan) {
        halo(b.x-44,b.y+22,70,Coral,0.80f);
        for (int i = -1; i <= 1; ++i) {
            line(b.x-45,b.y+26,b.x-250,b.y+52+i*43.0f,2.5f,Fade(Gold,blink));
        }
    } else if (game.dragon.attack == Attack::Wave) {
        DrawRectangleGradientV(32,575,933,35,Fade(Coral,0),Fade(Coral,blink));
        line(32,607,965,607,2.6f,Fade(Gold,blink));
    } else {
        const float target = std::clamp(center(game.player.box).x,163.0f,1050.0f);
        for(int i=-2;i<=2;++i){
            const float x=target+i*63.0f;
            line(x,165,x-24,592,2,Fade(Coral,blink));
            diamond(x-24,592,8,5,Fade(Gold,blink));
        }
    }
}

bool visible(Box box, float camera) { return box.x + box.w > camera - 100 && box.x < camera + ViewWidth + 110; }

} // namespace

Renderer::Renderer(const std::filesystem::path& assets) {
    const char* names[] = {"moonlit-conservatory.png","laundry-works.png","cinder-crown.png"};
    for (std::size_t i=0;i<scenery.size();++i) {
        const auto file = (assets / names[i]).string();
        if (FileExists(file.c_str())) scenery[i] = LoadTexture(file.c_str());
        if (scenery[i].id) SetTextureFilter(scenery[i],TEXTURE_FILTER_BILINEAR);
    }
    auto load = [&](const char* name,int size) {
        const auto file = (assets/name).string();
        Font font = FileExists(file.c_str()) ? LoadFontEx(file.c_str(),size,nullptr,0) : GetFontDefault();
        SetTextureFilter(font.texture,TEXTURE_FILTER_BILINEAR);
        return font;
    };
    display = load("Cinzel.ttf",115);
    body = load("Barlow-Regular.ttf",56);
    particles.reserve(180);
}

Renderer::~Renderer() {
    if (body.texture.id != GetFontDefault().texture.id) UnloadFont(body);
    if (display.texture.id != GetFontDefault().texture.id) UnloadFont(display);
    for (const auto texture : scenery) if (texture.id) UnloadTexture(texture);
}

void Renderer::backdrop(int stage, float pan, float time, bool title) const {
    const auto texture = scenery[static_cast<std::size_t>(stage)];
    const Palette& palette = palettes[stage];
    ClearBackground(Ink);
    if (texture.id) {
        const float width = title ? 1280.0f : 1460.0f;
        const float height = width * texture.height / texture.width;
        const float shift = title ? 0 : -pan * 0.152f;
        DrawTexturePro(texture,{0,0,static_cast<float>(texture.width),static_cast<float>(texture.height)},
            {shift,title ? -32.0f : -104.0f,width,height},{},0,WHITE);
    }
    if (title) {
        DrawRectangleGradientH(0,0,910,ViewHeight,Fade(Ink,0.93f),Fade(Ink,0.02f));
        DrawRectangleGradientV(0,542,ViewWidth,178,Fade(Ink,0),Fade(Ink,0.77f));
    } else {
        DrawRectangle(0,0,ViewWidth,ViewHeight,Fade(Ink,0.25f));
        DrawRectangleGradientV(0,420,ViewWidth,203,Fade(palette.fog,0),Fade(palette.fog,0.69f));
        DrawRectangleGradientV(0,602,ViewWidth,118,Fade(palette.fog,0.69f),Fade(Ink,0.99f));
    }
    for(int i=0;i<(title ? 39 : 59); ++i) {
        const float x = std::fmod(hash(i*49)*1400 + time*(5+hash(i*5)*9) - pan*0.23f + 2800.0f,1400.0f)-25;
        const float y = 115 + hash(i*31)*530 + std::sin(time*0.73f + i)*20;
        const float opacity = 0.14f + 0.13f*std::sin(i*13 + time*1.9f);
        DrawCircleV({x,y},0.65f+hash(i*17)*1.6f,Fade(palette.accent,opacity));
    }
}

void Renderer::drawWorld(const Game& g, bool useShake) const {
    const int stage = g.progress.stage;
    const auto& palette = palettes[stage];
    const auto& room = g.level();
    const float cam = g.camera;
    backdrop(stage, cam, g.time, false);
    const float wobble = useShake ? g.shake * 16 : 0;
    const Camera2D camera{{-g.camera+std::sin(g.time*87)*wobble,std::cos(g.time*105)*wobble*0.48f},{},0,1};
    BeginMode2D(camera);
    for (const auto floor : room.stone) {
        if (!visible(floor,cam)) continue;
        masonry(floor,palette,stage);
        if (floor.h > 35 && stage == 0) {
            for (float x=floor.x+45;x<floor.x+floor.w-18;x+=153) {
                const float seed=hash(static_cast<int>(x));
                const float height=9+seed*23;
                line(x,floor.y,x+6,floor.y-height,1.5f,palette.edge);
                ellipse(x+7,floor.y-height,4,2.4f,palette.accent);
                if (seed > 0.51f) halo(x+7,floor.y-height,17,Aqua,0.28f);
            }
        }
    }
    for (const auto ladder : room.ladders) {
        const float x=ladder.x+3;
        line(x,ladder.y-5,x,ladder.y+ladder.h,4.4f, Gold);
        line(x+ladder.w-6,ladder.y-5,x+ladder.w-6,ladder.y+ladder.h,4.4f,Gold);
        for (float y=ladder.y+6;y<ladder.y+ladder.h;y+=14.5f)
            line(x,y,x+ladder.w-6,y,2.6f,Fade(Paper,0.77f));
    }
    for (const auto spike : room.spikes) {
        for (float x=spike.x;x<spike.x+spike.w-3;x+=10) {
            tri({x,spike.y+spike.h},{x+5,spike.y-8},{x+10,spike.y+spike.h},Coral);
            tri({x+5,spike.y-8},{x+10,spike.y+spike.h},{x+6,spike.y+spike.h},Fade(Ink,0.45f));
        }
    }
    for (const auto& lift : room.lifts) {
        const Box r = lift.at(g.time);
        line(r.x+4,r.y+r.h/2,r.x+4,lift.rail.y-lift.travel-42,2.2f,Fade(Gold,0.68f));
        line(r.x+r.w-4,r.y+r.h/2,r.x+r.w-4,lift.rail.y-lift.travel-42,2.2f,Fade(Gold,0.68f));
        masonry(r,palette,1);
        for(int i=0;i<3;++i) diamond(r.x+r.w/2+(i-1)*14.0f,r.y+10,3,3,Gold);
        drawLantern(r.x+r.w/2,r.y-19,palette.accent,true,g.time);
    }
    for (const auto& trap : room.socks) {
        const float age = g.sockPhase(trap);
        if (age > 1.05f && age < 1.72f) {
            for (float y=trap.top;y<trap.bottom;y+=19) {
                line(trap.x,y,trap.x,y+8,1.4f,Fade(Coral,0.31f + 0.25f*std::sin(age*28)));
            }
            halo(trap.x,trap.top,34,Coral,0.62f);
            diamond(trap.x,trap.top,8,12,Coral);
        }
        const Box sock = g.sockBox(trap);
        if (sock.w > 0) {
            DrawRectangleRounded({sock.x+10,sock.y,15,28},0.35f,4,Paper);
            ellipse(sock.x+12,sock.y+26,13,7,Paper);
            line(sock.x+10,sock.y+5,sock.x+24,sock.y+5,3,Coral);
            line(sock.x+10,sock.y+9,sock.x+24,sock.y+9,2,Coral);
            line(sock.x+12,sock.y-20,sock.x+12,sock.y-5,2,Fade(Coral,0.68f));
        }
    }
    if (stage == 1) {
        const float age = g.beamPhase();
        for(float x : {2157.0f,2288.0f}) {
            DrawRectangleRec({x-6,574,12,39},Ink);
            halo(x,582,19,Coral,0.38f);
            DrawCircleV({x,582},6,age > 1.49f ? Gold : Coral);
        }
        if (age > 1.49f) {
            const bool active = age > 2.14f;
            const float pulse = 0.16f+0.12f*std::sin(age*61);
            DrawRectangleRec({2157,574,131,16}, Fade(active ? Coral : Gold, active ? 0.46f : pulse));
            line(2157,582,2288,582,active ? 5 : 1.5f,active ? WhiteSand : Fade(Gold,0.64f));
        }
    }
    for (std::size_t i=0;i<room.motes.size();++i) {
        const auto pos = room.motes[i];
        if (!(g.progress.motes & (1u << i))) {
            const float y=pos.y + std::sin(g.time*3.6f + i)*4;
            halo(pos.x,y,18,Gold,0.32f);
            diamond(pos.x,y,5.5f,7.5f,Gold);
            diamond(pos.x,y-1,2,3,WhiteSand);
        }
    }
    for (std::size_t i=0;i<room.keys.size();++i) {
        const auto pos = room.keys[i];
        if (!(g.progress.keys & (1u << i))) {
            const float y=pos.y + std::sin(g.time*3.6f + i)*4;
            halo(pos.x,y,44,Aqua,0.52f);
            diamond(pos.x,y,13.5f,20,Aqua);
            diamond(pos.x,y,6.6f,12,WhiteSand);
            line(pos.x-14,y,pos.x+14,y,1.3f,Paper);
            DrawCircleLines(static_cast<int>(pos.x),static_cast<int>(y),21.0f,Fade(Aqua,0.52f));
        }
    }
    if (stage < LevelCount-1) {
        const auto p=room.checkpoint;
        line(p.x,p.y,p.x,p.y-66,4.0f,palette.edge);
        line(p.x-12,p.y-62,p.x+11,p.y-62,2.5f,Gold);
        drawLantern(p.x,p.y-49,Gold,g.progress.checkpoint,g.time);
    }
    for (const auto pos : room.portals) drawDoor(pos,Aqua,true,true,g.time);
    drawDoor(room.exit,Gold,stage==2 ? g.dragon.hp==0 : g.progress.keys==AllKeys,false,g.time);
    for (const auto& hint : room.hints) {
        const auto x = hint.x;
        line(x,612,x,584,3.5f,palette.edge);
        DrawRectangleRec({x-14,573,28,16},Deep);
        DrawRectangleLinesEx({x-14,573,28,16},1.3f,palette.edge);
        diamond(x,581,3,4,Gold);
    }
    for (std::size_t i=0;i<g.minions.size();++i) {
        if (g.minions[i].hp && visible(g.minions[i].box,cam)) minion(g.minions[i],room.patrols[i].shooter,g.time);
    }
    if(stage==2) drawDragon(g);
    for (const auto& shot : g.shots) {
        const Color color = shot.kind == ShotKind::Spark ? Gold : (shot.kind == ShotKind::Spore ? Aqua : Coral);
        const float x=shot.pos.x, y=shot.pos.y;
        const float trail=shot.velocity.x*0.069f;
        if (shot.kind==ShotKind::Wave) {
            tri({x-18,y+20},{x+14,y-31},{x+25,y+20},Coral);
            tri({x-5,y+17},{x+13,y-16},{x+17,y+17},Gold);
        } else {
            line(x-trail,y-shot.velocity.y*0.067f,x,y,shot.radius*0.85f,Fade(color,0.54f));
            halo(x,y,shot.radius*3.4f,color,0.51f);
            DrawCircleV({x,y},shot.radius*0.65f,color);
            DrawCircleV({x,y},shot.radius*0.31f,WhiteSand);
        }
    }
    for (const auto& particle : particles) {
        const float alpha=particle.life / particle.duration;
        diamond(particle.pos.x,particle.pos.y,particle.size*alpha,particle.size*alpha,Fade(particle.color,alpha));
    }
    courier(g.player,g.time);
    auto doorPrompt = [&](Vec p, Color color, const char* hint) {
        if (!g.near(p,56)) return;
        const float y=p.y-132;
        DrawRectangleRounded({p.x-72,y,144,29},0.22f,5,Fade(Ink,0.94f));
        DrawRectangleLinesEx({p.x-72,y,144,29},1,Fade(color,0.61f));
        centered(hint,p.x,y+4,17,color);
    };
    for (const auto p:room.portals) doorPrompt(p,Aqua,"E  /  WAYDOOR");
    doorPrompt(room.exit,Gold,"E  /  OPEN DOOR");
    EndMode2D();
    hud(g);
}

void Renderer::update(float dt) {
    for(auto& p:particles) {
        p.life -= dt;
        p.pos.x += p.velocity.x * dt;
        p.pos.y += p.velocity.y * dt;
        p.velocity.y += dt * 188;
    }
    std::erase_if(particles,[](const Particle& p){return p.life <= 0;});
}

void Renderer::react(Game& game, std::uint32_t events) {
    auto has = [events](Event e){return (events & (1u << static_cast<unsigned>(e))) != 0;};
    if (has(Event::Portal) || has(Event::Victory)) clearEffects();
    if (!events) return;
    auto burst = [&](Vec origin, Color color, int count, float speed) {
        const int seed = static_cast<int>((particleSeed++ & 0xffffu)*113u);
        for(int i=0;i<count && particles.size()<220;++i) {
            const float angle = Pi*2*hash(seed+i*7);
            const float force = speed*(0.24f+hash(seed+i*41)*0.76f);
            const float age=0.20f+hash(seed+i*67)*0.54f;
            particles.push_back({origin,{std::cos(angle)*force,std::sin(angle)*force},color,age,age,2+hash(seed+i)*4});
        }
    };
    const auto p=center(game.player.box);
    if (has(Event::Jump)) burst({p.x,p.y+23},Mist,12,105);
    if (has(Event::Dash)) burst(p,Aqua,20,175);
    if (has(Event::Hurt)) burst(p,Coral,23,167);
    if (has(Event::Collect)) burst(p,Gold,18,122);
    if (has(Event::Key) || has(Event::Checkpoint) || has(Event::Portal)) burst(p,Aqua,38,170);
    if (has(Event::Hit) && game.progress.stage==2) burst(center(game.dragonCore()),Coral,13,115);
}

} // namespace boo
