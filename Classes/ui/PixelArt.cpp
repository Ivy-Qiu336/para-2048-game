#include "GameView.hpp"

#include <algorithm>
#include <array>
#include <map>

namespace puzzle2048 {
namespace {

constexpr int ink = 0x212344;
using Glyph = std::array<int, 7>;

const std::map<char, Glyph> glyphs = {
    {'0',{{31,17,17,17,17,17,31}}}, {'1',{{4,12,4,4,4,4,14}}},
    {'2',{{31,1,1,31,16,16,31}}},     {'3',{{31,1,1,15,1,1,31}}},
    {'4',{{17,17,17,31,1,1,1}}},     {'5',{{31,16,16,31,1,1,31}}},
    {'6',{{31,16,16,31,17,17,31}}}, {'7',{{31,1,2,4,8,8,8}}},
    {'8',{{31,17,17,31,17,17,31}}}, {'9',{{14,17,17,15,1,1,14}}},
    {'A',{{14,17,17,31,17,17,17}}}, {'C',{{15,16,16,16,16,16,15}}},
    {'E',{{31,16,16,30,16,16,31}}}, {'G',{{15,16,16,23,17,17,15}}},
    {'L',{{16,16,16,16,16,16,31}}}, {'M',{{17,27,31,21,17,17,17}}},
    {'O',{{14,17,17,17,17,17,14}}}, {'R',{{30,17,17,30,20,18,17}}},
    {'V',{{17,17,17,17,17,10,4}}},  {'!',{{4,4,4,4,4,0,4}}},
    {' ',{{0,0,0,0,0,0,0}}}
};

}  

void GameView::fill(int x, int y, int w, int h, int color) {
    blocks_.push_back({{x,y,w,h}, color});
}

void GameView::pixelText(int center, int top, const std::string& value, int scale, bool raised) {
    const int advance = raised ? 7 : 6;
    const int widthUnits = (static_cast<int>(value.size()) - 1) * advance + 5;
    const int left = center - widthUnits * scale / 2;
    const int border = std::max(2, scale / 3);

    for (int pass = raised ? 0 : 2; pass < 3; ++pass) {
        int origin = left;
        for (char ch : value) {
            const auto& glyph = glyphs.at(ch);
            for (int row = 0; row < 7; ++row) {
                for (int col = 0; col < 5; ++col) {
                    if ((glyph[row] & (16 >> col)) == 0) {
                        continue;
                    }
                    const int x = origin + col * scale;
                    const int y = top + row * scale;
                    if (pass < 2) {
                        const int dy = pass == 0 ? border * 2 : 0;
                        fill(x - border, y - border + dy, scale + 2 * border,
                             scale + 2 * border, pass == 0 ? 0x433058 : ink);
                    } else {
                        const int gold = row == 0 ? 0xfff6ac : (row < 5 ? 0xffdd33 : 0xffa92f);
                        fill(x, y, scale, scale, raised ? gold : ink);
                    }
                }
            }
            origin += advance * scale;
        }
    }
}

void GameView::cloud(int x, int y, int s) {
    const int shade = game_.wallet().sunset ? 0xfbb5ab : 0xa7ebff;
    fill(x, y, 33*s, 3*s, shade);
    fill(x+3*s, y-3*s, 26*s, 4*s, 0xfffef7);
    fill(x+6*s, y-6*s, 8*s, 3*s, 0xfffef7);
    fill(x+8*s, y-8*s, 4*s, 2*s, 0xfffef7);
    fill(x+15*s, y-7*s, 10*s, 4*s, 0xfffef7);
    fill(x+17*s, y-10*s, 6*s, 3*s, 0xfffef7);
}

void GameView::tree(int x, int ground, int s) {
    const bool sunset = game_.wallet().sunset;
    const int shade = sunset ? 0x993959 : 0x17664e;
    const int leaf = sunset ? 0xeb6652 : 0x2ca552;
    const int light = sunset ? 0xffac52 : 0x80d54b;
    fill(x-2*s,ground-16*s,4*s,16*s,0x693b42);
    fill(x-s,ground-15*s,s,15*s,0xb46945);
    for (int i = 0; i < 5; ++i) {
        fill(x+(i+1)*s,ground-(7+i)*s,2*s,2*s,0x693b42);
    }
    const int widths[] = {3,5,6,7,8,8,9,9,9,8,7,5};
    for (int i=0; i<12; ++i) {
        const int w = widths[i];
        const int y = ground - (36 - 2*i)*s;
        fill(x-w*s,y,2*w*s,2*s,shade);
        if (i < 10) {
            fill(x-(w-1)*s,y,(2*w-3)*s,2*s,leaf);
        }
        if (i < 7) {
            fill(x-(w-1)*s,y,(w+1)*s,2*s,light);
        }
    }
    for (int i=0; i<5; ++i) {
        const int offsets[] = {-5,2,5,-2,0};
        const int heights[] = {23,30,24,28,19};
        const int px = x + offsets[i]*s;
        const int py = ground - heights[i]*s;
        fill(px,py,s,2*s,shade);
        fill(px-s,py+s,2*s,2*s,0xe43f53);
        fill(px-s,py+s,s,s,0xff9281);
    }
}

void GameView::bench(int x, int y) {
    for (int post : {x+12,x+114}) {
        fill(post,y-81,9,81,0x513348);
    }
    for (int row : {y-74,y-52,y-30}) {
        fill(x,row,136,14,0x873f36);
        fill(x,row,136,8,0xe9914c);
    }
}

void GameView::scenery() {
    const bool sunset = game_.wallet().sunset;
    const int blue[] = {0x38aaff,0x64caff,0x96e3ff,0xc7f4ff,0xe6fcff};
    const int pink[] = {0x8558be,0xca78b4,0xff9b92,0xffc98b,0xffe2ab};
    const auto sky = sunset ? pink : blue;
    for (int i=0; i<5; ++i) {
        const int top = i*136;
        fill(0,top,width,136,sky[i]);
        if (i > 0) {
            for (int x=0; x<width; x+=16) {
                fill(x,top-8,8,8,sky[i]);
                fill(x+8,top,8,8,sky[i-1]);
            }
        }
    }
    cloud(40,104,7);
    cloud(970,153,8);
    cloud(210,279,4);
    cloud(790,75,4);
    for (int i=0; i<2; ++i) {
        const int x = i ? 999 : 0;
        for (int j=0; j<8; ++j) {
            fill(x+30*j,612-(j%3)*12,80,82+(j%3)*12,sunset ? 0xc47380 : 0x8bd878);
        }
    }
    tree(90,680,9);
    tree(1184,680,10);
    tree(355,680,4);
    tree(935,680,5);
    bench(189,680);
    bench(965,680);
    const int grass = sunset ? 0xb35169 : 0x2b9348;
    fill(0,680,width,120,0x8a4b44);
    fill(0,680,width,40,grass);
    fill(0,680,width,12,sunset ? 0xffb24d : 0x85dc44);
    for (int i=0; i<40; ++i) {
        const int x = i*32;
        fill(x,716,16,8+i%3*4,grass);
        fill(x+8,746+(i%3)*12,10,9,0x693846);
        fill(x+16,736+(i%4)*12,9,7,0xb96b4d);
        if (i%3 == 0) {
            fill(x,664,5,16,grass);
            fill(x+5,670,6,10,grass);
            fill(x-3,659,10,8,0xffdb41);
        }
    }
}

}  
