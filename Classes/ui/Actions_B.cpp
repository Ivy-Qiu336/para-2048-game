// Contribution split for GitHub attribution.
// Original file: Classes/ui/Actions.cpp
// B (刘茁希): constructor, music, takeCue, confirm, startRound, act.
// B's result/cue branch inside GameView::move is shown as a comment excerpt below.
// The complete buildable implementation remains in the original Canvas submission.

#include "GameView.hpp"

namespace puzzle2048 {

GameView::GameView(const std::string& directory) : game_(directory) {
    draw();
}

const char* GameView::music() const {
    if (!sound_ || page_ == Page::Result) {
        return "";
    }
    return page_ == Page::Round ? "play" : "menu";
}

Cue GameView::takeCue() {
    const auto result = sound_ ? cue_ : Cue::None;
    cue_ = Cue::None;
    return result;
}

void GameView::confirm() {
    if (page_ == Page::Result) {
        act(game_.state().status == Status::Playing ? Action::Continue : Action::Restart);
    }
}

void GameView::startRound(Action action) {
    if (action == Action::Resume) {
        if (!game_.resumeClassic()) {
            notice_ = u8"没有可恢复的经典存档";
            return;
        }
    } else if (action == Action::Classic) {
        game_.startClassic();
    } else {
        game_.startChallenge(action == Action::First ? 0 : 1);
    }
    page_ = Page::Round;
}

void GameView::act(Action action) {
    if (action == Action::None) {
        return;
    }
    if ((action == Action::Undo || action == Action::Hint) && page_ != Page::Round) {
        return;
    }
    if (action == Action::Sound) {
        sound_ = !sound_;
        draw();
        return;
    }
    notice_.clear();
    switch (action) {
        case Action::Menu: page_ = Page::Menu; break;
        case Action::First:
        case Action::Second:
        case Action::Resume:
        case Action::Classic:
            startRound(action);
            break;
        case Action::Continue:
            if (page_ == Page::Result && game_.state().status == Status::Playing) {
                page_ = Page::Round;
            }
            break;
        case Action::Restart:
            if (page_ == Page::Round || page_ == Page::Result) {
                const auto& state = game_.state();
                if (state.mode == Mode::Classic) {
                    startRound(Action::Classic);
                } else {
                    startRound(state.challengeIndex == 0 ? Action::First : Action::Second);
                }
            }
            break;
        case Action::Scores:
            scorePage_ = 0;
            page_ = Page::Scores;
            break;
        case Action::Previous:
            if (scorePage_ > 0) {
                --scorePage_;
            }
            break;
        case Action::Next: ++scorePage_; break;
        case Action::Shop: page_ = Page::Shop; break;
        case Action::Redeem:
            if (page_ == Page::Shop && game_.redeem()) {
                notice_ = u8"兑换成功";
                cue_ = Cue::Redeem;
            }
            break;
        case Action::Day:
        case Action::Sunset:
            if (page_ == Page::Shop && game_.selectSkin(action == Action::Sunset)) {
                notice_ = u8"已切换皮肤";
            }
            break;
        case Action::Undo:
            if (page_ == Page::Round) {
                notice_ = game_.undo() ? u8"已撤销上一步" : u8"暂无可撤销的操作";
            }
            break;
        case Action::Hint:
            if (page_ == Page::Round) {
                requestHint();
            }
            break;
        default: break;
    }
    draw();
}

/*
B's branch inside GameView::move (full function in A's Actions_A.cpp):
    } else if (state.status != Status::Playing || (!reached && state.reached2048)) {
        page_ = Page::Result;
        cue_ = state.status == Status::Lost ? Cue::Over : Cue::Clear;
*/

}  // namespace puzzle2048
