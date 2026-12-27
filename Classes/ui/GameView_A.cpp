// Contribution split for GitHub attribution.
// Original file: Classes/ui/GameView.cpp
// A (邱栎): tile, round (board and round rendering).
// The complete buildable implementation remains in the original Canvas submission.

#include "GameView.hpp"

#include <algorithm>

namespace puzzle2048 {
namespace {
constexpr int ink = 0x212344;
constexpr int paper = 0xfff9de;
constexpr int gold = 0xffda4c;
constexpr int teal = 0x136861;
constexpr int muted = 0x52526b;
constexpr std::size_t pageSize = 8;
}  // namespace

void GameView::tile(int x, int y, int side, int value, bool sunset) {
    static constexpr int day[] = {0xc9dfda,0xfff8d4,0xffe58b,0xffbb65,0xff936d,0xff7785,
                       0xf5a0c4,0xc4a6ff,0x91bbff,0x72deef,0x72eab3,0xffd12e,0xff8ae0};
    static constexpr int night[] = {0xd6bee3,0xffeee5,0xffced2,0xffa2cb,0xf890b8,0xef99ed,
                         0xcba4ff,0x99abff,0x86def9,0x7df3da,0xffc677,0xffed68,0xff8258};
    int level = 0;
    for (int n = value; n > 1; n /= 2) {
        ++level;
    }
    const int color = (sunset ? night : day)[level > 12 ? 12 : level];
    fill(x,y,side,side,ink);
    fill(x+4,y+4,side-8,side-8,color);
    if (value == 0) {
        return;
    }
    fill(x+5,y+5,side-10,5,0xfff8ed);
    fill(x+5,y+side-10,side-10,6,sunset ? 0xb37699 : 0xba8966);
    const auto number = std::to_string(value);
    const int scale = std::min((side-34)/7,(side-12)/(6*static_cast<int>(number.size())-1));
    pixelText(x+side/2,y+(side-7*scale)/2,number,scale,false);
}

void GameView::round() {
    const auto& s = game_.state();
    const bool classic = s.mode == Mode::Classic;
    const bool sunset = game_.wallet().sunset;
    const auto area = boardArea();
    panel(area,sunset ? 0x7a568a : 0x367878);
    for (int row=0; row<kSize; ++row) {
        for (int col=0; col<kSize; ++col) {
            tile(area.x+16+col*138,area.y+16+row*138,130,s.board[row][col],sunset);
        }
    }
    panel({752,106,376,576},paper);
    text(940,149,28,classic ? u8"经典模式" : u8"固定挑战 " + std::to_string(s.challengeIndex+1));
    text(940,199,20,u8"本局得分",muted);
    const auto number = std::to_string(s.score);
    const int scale = std::min(8,326/(6*static_cast<int>(number.size())-1));
    pixelText(940,247-7*scale/2,number,scale,false);
    fill(782,296,316,4,0xdfcdb7);
    text(940,333,23,u8"目标数字  " + std::to_string(s.target));
    text(940,374,21,classic ? (s.reached2048 ? u8"已达成 2048，继续挑战" : u8"有效移动后生成 2 或 4") :
         u8"剩余 " + std::to_string(s.stepLimit - s.stepsUsed) + " / " + std::to_string(s.stepLimit) + u8" 步");
    text(940,426,22,notice_.empty() ? (classic ? u8"相同数字相遇即可合并" : u8"本关只使用初始方块") : notice_,teal);
    button({779,474,153,61},u8"撤销  Z",Action::Undo,false,game_.canUndo());
    button({948,474,153,61},u8"提示  H",Action::Hint,true);
    button({779,559,153,61},u8"重新开始",Action::Restart);
    button({948,559,153,61},u8"返回菜单",Action::Menu);
    if (game_.storageHealthy()) {
        text(640,756,22,u8"方向键 / WASD / 滑动移动　　Z 撤销　　H 提示　　Esc 菜单",paper);
    }
}

}  // namespace puzzle2048
