// Contribution split for GitHub attribution.
// Original file: Classes/ui/Actions.cpp
// A (邱栎): GameView::hit, gesture, requestHint, move.
// A's Undo/Hint cases inside GameView::act are shown as a comment excerpt below.
// The complete buildable implementation remains in the original Canvas submission.

#include "GameView.hpp"

#include <algorithm>
#include <cmath>

namespace puzzle2048 {

Action GameView::hit(int x, int y) const {
    for (const auto& button : buttons_) {
        if (button.area.contains(x, y)) {
            return button.action;
        }
    }
    return Action::None;
}

void GameView::gesture(int x, int y, int endX, int endY) {
    const auto pressed = hit(x, y);
    if (pressed != Action::None && pressed == hit(endX, endY)) {
        act(pressed);
        return;
    }
    if (page_ != Page::Round || !boardArea().contains(x, y)) {
        return;
    }
    const int dx = endX - x;
    const int dy = endY - y;
    if (std::max(std::abs(dx), std::abs(dy)) < 24) {
        return;
    }
    if (std::abs(dx) > std::abs(dy)) {
        move(dx > 0 ? Direction::Right : Direction::Left);
    } else {
        move(dy > 0 ? Direction::Down : Direction::Up);
    }
}

void GameView::requestHint() {
    Direction way;
    if (!game_.hint(way)) {
        return;
    }
    switch (way) {
        case Direction::Left:  notice_ = u8"建议向左移动"; break;
        case Direction::Right: notice_ = u8"建议向右移动"; break;
        case Direction::Up:    notice_ = u8"建议向上移动"; break;
        case Direction::Down:  notice_ = u8"建议向下移动"; break;
    }
}

void GameView::move(Direction direction) {
    if (page_ != Page::Round) {
        return;
    }
    const bool reached = game_.state().reached2048;
    const auto oldScore = game_.state().score;
    const bool changed = game_.move(direction);
    const auto& state = game_.state();
    notice_.clear();
    if (!changed) {
        notice_ = u8"无法移动，换个方向试试";
    } else if (state.status != Status::Playing || (!reached && state.reached2048)) {
        page_ = Page::Result;
        cue_ = state.status == Status::Lost ? Cue::Over : Cue::Clear;
    } else if (state.score > oldScore) {
        notice_ = u8"本步  +" + std::to_string(state.score - oldScore);
    }
    draw();
}

/*
A's cases inside GameView::act (full dispatcher is in B's Actions_B.cpp):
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
*/

}  // namespace puzzle2048
