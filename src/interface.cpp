#include "render.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace boo {
namespace {

constexpr Color Border{102,114,120,255};

void rule(float x, float y, float width, Color color = Gold) {
    DrawLineEx({x,y},{x+width,y},1,Fade(color,0.47f));
}

void jewel(float x, float y, float w, float h, Color tint) {
    DrawTriangle({x,y-h},{x-w,y},{x,y+h},tint);
    DrawTriangle({x,y-h},{x,y+h},{x+w,y},tint);
}

void card(float x, float y, float w, float h, Color border = Border) {
    DrawRectangleRounded({x,y,w,h},0.18f,8,Fade(Ink,0.94f));
    DrawRectangleRoundedLinesEx({x,y,w,h},0.18f,8,1,Fade(border,0.68f));
}

} // namespace

void Renderer::text(const char* value, float x, float y, float size, Color color, bool serif) const {
    DrawTextEx(serif ? display : body,value,{std::round(x),std::round(y)},size,serif ? 0.4f : 0.55f,color);
}

void Renderer::centered(const char* value, float x, float y, float size, Color color, bool serif) const {
    x -= MeasureTextEx(serif ? display : body,value,size,serif ? 0.4f : 0.55f).x * 0.5f;
    text(value,x,y,size,color,serif);
}

void Renderer::button(const char* label, float x, float y, float w, bool active, bool enabled) const {
    const Color tint = active ? Gold : (enabled ? Paper : Border);
    DrawRectangleRounded({x,y,w,39},0.23f,8,Fade(active ? Color{67,52,46,255} : Ink,active ? 0.95f : 0.70f));
    DrawRectangleRoundedLinesEx({x,y,w,39},0.23f,8,1,Fade(tint,active ? 0.73f : 0.25f));
    if (active) jewel(x+17,y+20,4,6,Gold);
    text(label,x+34,y+7,21,tint);
    if (active) {
        DrawLineEx({x+w-25,y+19},{x+w-13,y+19},1.5f,Gold);
        DrawLineEx({x+w-17,y+15},{x+w-13,y+19},1.5f,Gold);
        DrawLineEx({x+w-17,y+23},{x+w-13,y+19},1.5f,Gold);
    }
}

void Renderer::hud(const Game& g) const {
    const int stage = g.progress.stage;
    char buffer[96]{};
    card(27,22,224,66);
    text("LANTERN LIFE",43,29,13,Mist);
    for (int i=0;i<MaxHealth;++i) {
        const float x = 52+i*24.0f;
        const auto color = g.player.hp > i ? Gold : Color{61,65,76,255};
        jewel(x,61,8,11,color);
        if (g.player.hp > i) jewel(x,59,3,4,Paper);
    }
    const float dash = 1 - g.player.dashCooldown / 0.73f;
    text("DASH",177,37,13,Mist);
    DrawRectangleRounded({177,59,52,4},1,4,Color{59,66,79,255});
    DrawRectangleRounded({177,59,std::clamp(dash,0.0f,1.0f)*52,4},1,4,Aqua);
    card(1025,22,228,66);
    text("MOON KEY",1041,29,13,Mist);
    for (int i=0;i<(stage == 2 ? 1 : 3);++i) {
        const bool lit=stage==2 ? g.dragon.hp==0 : (g.progress.keys & (1u<<i))!=0;
        jewel(1051+i*25.0f,61,8,11,lit ? Aqua : Color{61,65,76,255});
        if(lit) jewel(1051+i*25.0f,60,3,5,Paper);
    }
    DrawLineEx({1137,38},{1137,72},1,Fade(Border,0.58f));
    text("MOTES",1160,29,13,Mist);
    std::snprintf(buffer,sizeof(buffer),"%02d / %02d",g.stageMotes(),static_cast<int>(g.level().motes.size()));
    text(buffer,1160,49,22,Paper);
    centered(g.level().name,640,23,22,Paper,true);
    for (int i=0;i<LevelCount;++i) jewel(617+i*23.0f,60,4,5,i==stage ? Gold : Fade(Paper,0.38f));
    rule(507,60,91,Mist);
    rule(682,60,91,Mist);

    if (g.banner > 0) {
        const float fade=std::clamp(g.banner*2.0f,0.0f,1.0f);
        DrawRectangleGradientH(327,115,313,113,Fade(Ink,0),Fade(Ink,fade*0.80f));
        DrawRectangleGradientH(640,115,313,113,Fade(Ink,fade*0.80f),Fade(Ink,0));
        std::snprintf(buffer,sizeof(buffer),"CHAPTER %02d",stage+1);
        centered(buffer,640,122,15,Fade(Gold,fade));
        centered(g.level().name,640,147,38,Fade(Paper,fade),true);
        centered(g.level().subtitle,640,197,19,Fade(Mist,fade));
    }
    if (g.noticeTime > 0) {
        const float fade=std::min(1.0f,g.noticeTime*2.3f);
        DrawRectangleGradientH(337,303,303,41,Fade(Ink,0),Fade(Ink,fade*0.85f));
        DrawRectangleGradientH(640,303,303,41,Fade(Ink,fade*0.85f),Fade(Ink,0));
        centered(g.notice.data(),640,311,24,Fade(Paper,fade));
    }

    const Hint* nearby = nullptr;
    for (const auto& hint : g.level().hints) {
        if (std::abs(center(g.player.box).x - hint.x) < 108) {
            nearby = &hint;
            break;
        }
    }
    DrawRectangleGradientV(0,640,ViewWidth,80,Fade(Ink,0.01f),Fade(Ink,0.95f));
    if (stage==2 && g.dragon.hp>0 && g.dragon.awake>0.3f) {
        card(373,638,534,56);
        centered("THE CINDER KEEPER",640,645,15,Coral,true);
        DrawRectangleRounded({395,670,490,6},1,6,Color{74,45,68,255});
        DrawRectangleRounded({395,670,490.0f*g.dragon.hp/DragonHealth,6},1,6,Coral);
        for(int i=1;i<=2;++i) {
            const float x=395+i*(490.0f/3.0f);
            DrawLineEx({x,668},{x,678},2,Ink);
        }
    } else if (nearby) {
        centered(nearby->title,640,648,14,Gold);
        centered(nearby->text,640,670,22,Paper);
    } else {
        const char* goal=stage==2 ? "Open the last door" : (g.progress.keys==AllKeys ? "Open the moon door" : "Find three moon key shards");
        centered(goal,640,661,19,Mist);
    }
    text("F  CAST",27,677,17,Mist);
    text("SHIFT  DASH",118,677,17,Mist);
    text("ESC  PAUSE",1167,677,17,Mist);
}

void Renderer::drawMenu(Screen screen, int cursor, bool canContinue, const Options& options,
                        const Game& game, bool confirming, float time) const {
    if (screen == Screen::Title) {
        backdrop(0,0,time,true);
        DrawRectangleLinesEx({25,25,1230,670},1,Fade(Paper,0.28f));
        rule(75,136,76,Gold);
        jewel(161,136,4,6,Gold);
        text("Boo",69,155,129,Paper,true);
        text("and the Moon Door",76,293,46,Paper,true);
        text("Help a lost lantern courier find the way home.",78,357,23,Mist);
        const char* labels[] = {"Continue","Begin adventure","Field guide","Settings","Quit"};
        for (int i=0; i<(canContinue ? 5 : 4); ++i) {
            const int index = i + (canContinue ? 0 : 1);
            const char* label = canContinue && index == 1 ? "New adventure" : labels[index];
            button(label,78,409+i*48.0f,285,i==cursor);
        }
        text("ARROWS + ENTER",1068,655,17,Paper);
        if (!confirming) return;
    }

    if (screen != Screen::Title && screen != Screen::Pause && screen != Screen::Ending) {
        backdrop(0,0,time,true);
    }
    if (screen == Screen::Ending) backdrop(0,0,time,true);
    DrawRectangle(0,0,ViewWidth,ViewHeight,Fade(Ink,screen == Screen::Pause ? 0.71f : 0.58f));

    if (confirming) {
        card(359,223,562,270,Gold);
        centered("Start a new adventure?",640,253,32,Paper,true);
        centered("This replaces your current checkpoint.",640,308,23,Mist);
        button("Keep current adventure",432,364,416,cursor==0);
        button("Start over",432,411,416,cursor==1);
        return;
    }

    if (screen == Screen::Pause) {
        card(393,131,494,457,Gold);
        centered("Paused",640,169,51,Paper,true);
        centered(game.level().name,640,238,20,Mist);
        rule(468,277,344);
        const char* labels[] = {"Resume","Return to checkpoint","Field guide","Settings","Main menu"};
        for (int i=0;i<5;++i) button(labels[i],459,299+i*47.0f,362,cursor==i);
        return;
    }
    if (screen == Screen::Settings) {
        card(347,151,586,422,Gold);
        centered("Settings",640,181,50,Paper,true);
        rule(408,252,464);
        char volume[64];
        std::snprintf(volume,sizeof(volume),"Volume                           %d%%",options.volume*10);
        const char* labels[] = {volume,options.shake ? "Screen shake                 On" : "Screen shake                 Off",
                                options.fullscreen ? "Fullscreen                      On" : "Fullscreen                      Off","Back"};
        for (int i=0;i<4;++i) button(labels[i],425,278+i*48.0f,430,cursor==i);
        centered("Use LEFT and RIGHT to change a setting.",640,493,19,Mist);
        return;
    }
    if (screen == Screen::Controls) {
        card(352,91,576,555,Gold);
        centered("Field guide",640,122,49,Paper,true);
        rule(409,193,462);
        const char* keys[]={"A / D or LEFT / RIGHT","W / S or UP / DOWN","SPACE or Z","LEFT SHIFT or X","F or C","E or UP","ESC or P","R"};
        const char* actions[]={"Move","Climb ladders","Jump / double jump","Dash","Cast lantern sparks","Use a door","Pause","Return to checkpoint"};
        for(int i=0;i<8;++i) {
            const float y=210+i*34.0f;
            text(keys[i],411,y,18,Gold);
            text(actions[i],663,y,19,Paper);
        }
        centered("Collect three moon key shards to open each chapter door.",640,499,18,Mist);
        centered("Gold motes are optional collectibles.",640,524,18,Mist);
        button("Back",465,568,350,true);
        return;
    }
    if (screen == Screen::Ending) {
        card(352,150,576,430,Gold);
        jewel(640,188,7,11,Gold);
        centered("Boo made it home",640,212,48,Paper,true);
        centered("The lantern led to the very last door.",640,282,23,Mist);
        rule(425,327,430);
        char score[56];
        std::snprintf(score,sizeof(score),"%d / 21  MOTES FOUND",game.totalMotes());
        centered(score,545,356,21,Gold);
        std::snprintf(score,sizeof(score),"%d  CHECKPOINT RETURNS",game.progress.deaths);
        centered(score,745,356,20,Gold);
        button("Play again",462,422,356,cursor==0);
        button("Main menu",462,472,356,cursor==1);
    }
}

} // namespace boo
