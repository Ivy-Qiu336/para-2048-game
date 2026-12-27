// Contribution split for GitHub attribution.
// Original file: Classes/ui/GameView.cpp
// B (刘茁希): text, panel, button, draw, menu, result, shop, scores.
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

void GameView::text(int x, int y, int size, const std::string& label, int color) {
    if (!label.empty()) {
        labels_.push_back({x,y,size,color,label});
    }
}

void GameView::panel(Box r, int color) {
    fill(r.x+6,r.y+10,r.width-12,r.height,0x56374c);
    fill(r.x+6,r.y,r.width-12,r.height,ink);
    fill(r.x,r.y+6,r.width,r.height-12,ink);
    fill(r.x+6,r.y+6,r.width-12,r.height-12,color);
    fill(r.x+10,r.y+6,r.width-20,4,0xfffce8);
}

void GameView::button(Box r, const std::string& label, Action action, bool primary, bool enabled) {
    const int face = primary ? gold : 0xfffdf0;
    panel(r, enabled ? face : 0xd6d5d0);
    fill(r.x+6,r.y+r.height-12,r.width-12,6,enabled ? (primary ? 0xf69a30 : 0xd6c4aa) : 0xb6b4b6);
    text(r.x+r.width/2, r.y+r.height/2-2, r.height >= 64 ? 26 : 21,
         label, enabled ? ink : muted);
    if (enabled) {
        buttons_.push_back({r,action});
    }
}

void GameView::draw() {
    blocks_.clear();
    labels_.clear();
    buttons_.clear();
    scenery();
    switch (page_) {
        case Page::Menu: menu(); break;
        case Page::Round: round(); break;
        case Page::Result: result(); break;
        case Page::Scores: scores(); break;
        case Page::Shop: shop(); break;
    }
    button({1112,22,146,52},sound_ ? u8"声音 开" : u8"声音 关",Action::Sound);
    if (!game_.storageHealthy()) {
        text(640,756,22,u8"本地数据异常，请检查存档目录及写入权限",paper);
    }
}

void GameView::menu() {
    pixelText(640,61,"2048",20,true);
    text(640,250,29,u8"像素公园");
    button({417,292,446,69},u8"开始经典模式",Action::Classic,true);
    button({417,377,446,62},u8"继续上次游戏",Action::Resume,false,game_.hasClassicSave());
    const auto& levels = Game::challenges();
    for (int i=0; i<2; ++i) {
        const auto& level = levels[i];
        button({417+i*228,458,218,62},u8"挑战 " + std::to_string(i+1) +
               "   " + std::to_string(level.stepLimit) + u8" 步合 " + std::to_string(level.target),
               i == 0 ? Action::First : Action::Second);
    }
    button({417,540,218,60},u8"排行榜",Action::Scores);
    button({645,540,218,60},u8"积分兑换",Action::Shop);
    std::string note = game_.hasClassicSave() ? u8"新开经典局会替换当前存档" : u8"经典模式自动保存进度";
    text(640,643,21,notice_.empty() ? note : notice_);
    if (game_.storageHealthy()) {
        text(640,756,22,u8"方向键 / WASD 移动　·　也可在棋盘上滑动",paper);
    }
}

void GameView::result() {
    const auto& s = game_.state();
    const bool lost = s.status == Status::Lost;
    const bool playing = s.status == Status::Playing;
    pixelText(640,122,lost ? "GAME OVER" : "CLEAR!",lost ? 15 : 19,true);
    panel({380,309,520,300},paper);
    const bool classic = s.mode == Mode::Classic;
    std::string title = lost ? (classic ? u8"棋盘已满，无法继续移动" : u8"步数用尽，挑战结束") :
                               (playing ? u8"达成 2048！可以继续挑战" : u8"挑战通关！");
    text(640,358,28,title);
    text(640,421,29,u8"本局得分  " + std::to_string(s.score));
    text(640,468,22,playing ? u8"本局结束时结算积分" :
         u8"积分 +" + std::to_string(s.score) + u8"    余额 " + std::to_string(game_.wallet().points),teal);
    button({407,510,224,66},playing ? u8"继续挑战" : u8"再来一局",playing ? Action::Continue : Action::Restart,true);
    button({649,510,224,66},u8"返回菜单",Action::Menu);
    text(640,649,21,playing ? u8"按 Enter 继续" : u8"按 Enter 再来一局");
}

void GameView::shop() {
    const auto wallet = game_.wallet();
    panel({262,97,756,558},paper);
    text(640,151,36,u8"积分兑换");
    text(640,209,26,u8"可用积分  " + std::to_string(wallet.points),teal);
    for (int i=0; i<2; ++i) {
        const int x = 300 + i*354;
        text(x+163,272,24,i ? u8"落日莓果" : u8"晴空草地");
        for (int j=0; j<4; ++j) {
            tile(x+4+j*80,306,78,2 << j,i != 0);
        }
    }
    button({302,409,322,63},wallet.sunset ? u8"使用晴空草地" : u8"使用中",
           Action::Day,false,wallet.sunset);
    if (wallet.unlocked) {
        button({656,409,322,63},wallet.sunset ? u8"使用中" : u8"使用落日莓果",
               Action::Sunset,false,!wallet.sunset);
    } else {
        button({656,409,322,63},u8"5000 积分兑换",Action::Redeem,true,wallet.points>=kSkinPrice);
    }
    std::string note = u8"皮肤已解锁，可随时切换";
    if (!wallet.unlocked) {
        note = wallet.points < kSkinPrice ? u8"还差 " + std::to_string(kSkinPrice-wallet.points) +
               u8" 积分，完成对局即可积累" : u8"兑换后立即启用新皮肤";
    }
    text(640,524,25,notice_.empty() ? note : notice_,teal);
    button({509,563,262,57},u8"返回菜单",Action::Menu);
}

void GameView::scores() {
    const auto list = game_.leaderboard();
    const auto pages = std::max<std::size_t>(1,(list.size()+pageSize-1)/pageSize);
    scorePage_ = std::min(scorePage_,pages-1);
    panel({318,63,644,603},paper);
    text(640,113,32,u8"经典排行榜");
    text(640,161,20,u8"仅统计已结算的经典对局",muted);
    const auto start = scorePage_*pageSize;
    if (list.empty()) {
        text(640,342,26,u8"还没有已完成的经典对局");
    }
    for (std::size_t i=start; i<std::min(start+pageSize,list.size()); ++i) {
        const int y = 206+static_cast<int>(i-start)*41;
        fill(352,y-17,576,36,i==0 ? 0xffe383 : 0xeee7cd);
        text(429,y,22,std::to_string(i+1));
        text(725,y,22,std::to_string(list[i]));
    }
    button({355,550,137,59},u8"上一页",Action::Previous,false,scorePage_>0);
    button({512,550,256,59},u8"返回菜单",Action::Menu,true);
    button({788,550,137,59},u8"下一页",Action::Next,false,scorePage_+1<pages);
}

}  // namespace puzzle2048
