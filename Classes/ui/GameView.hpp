#pragma once

#include "rules/Game.hpp"

#include <string>
#include <vector>

namespace puzzle2048 {

enum class Page { Menu, Round, Result, Scores, Shop };
enum class Action {
    None, Classic, Resume, First, Second, Scores, Previous, Next, Shop, Redeem,
    Day, Sunset, Undo, Hint, Restart, Menu, Continue, Sound
};
enum class Cue { None, Over, Clear, Redeem };

struct Box {
    int x, y, width, height;
    bool contains(int px, int py) const {
        return px >= x && px < x + width && py >= y && py < y + height;
    }
};

struct Block { Box area; int rgb; };
struct Text { int x, y, size, rgb; std::string value; };
struct Button { Box area; Action action; };

class GameView {
public:
    static constexpr int width = 1280;
    static constexpr int height = 800;
    static Box boardArea() { return {148, 106, 576, 576}; }

    explicit GameView(const std::string& directory);
    void act(Action action);
    void move(Direction direction);
    void gesture(int startX, int startY, int endX, int endY);
    void confirm();
    Action hit(int x, int y) const;
    const char* music() const;
    bool soundEnabled() const { return sound_; }
    Cue takeCue();
    const std::vector<Block>& blocks() const { return blocks_; }
    const std::vector<Text>& labels() const { return labels_; }

private:
    void draw();
    void scenery();
    void tree(int x, int ground, int scale);
    void bench(int x, int ground);
    void cloud(int x, int y, int scale);
    void fill(int x, int y, int w, int h, int color);
    void panel(Box area, int color);
    void text(int x, int y, int size, const std::string& label, int color = 0x212344);
    void pixelText(int center, int top, const std::string& value, int scale, bool raised);
    void button(Box area, const std::string& label, Action action, bool primary = false,
                bool enabled = true);
    void menu();
    void round();
    void result();
    void shop();
    void scores();
    void tile(int x, int y, int side, int value, bool sunset);
    void startRound(Action action);
    void requestHint();

    Game game_;
    Page page_ = Page::Menu;
    std::size_t scorePage_ = 0;
    bool sound_ = true;
    Cue cue_ = Cue::None;
    std::string notice_;
    std::vector<Block> blocks_;
    std::vector<Text> labels_;
    std::vector<Button> buttons_;
};

}
