#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/utils/async.hpp>
#include <Geode/utils/file.hpp>
#include <gdr/gdr.hpp>
#include <gdr_convert.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <fstream>
#include <optional>
#include <span>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace {
struct ReplayInput {
    uint64_t frame;
    bool player2;
    bool down;
};

struct ReplayAnalysis {
    double framerate = 240.0;
    uint64_t lastFrame = 0;
    size_t player1Presses = 0;
    size_t player1Releases = 0;
    size_t player2Presses = 0;
    size_t player2Releases = 0;
    // Buckets count consecutive input-event gaps per player: <=1, 2, 3, ... >=12 frames.
    std::array<size_t, 12> gaps{};
};

struct FrameCounterReplay : gdr::Replay<FrameCounterReplay, gdr::Input<>> {
    FrameCounterReplay() : gdr::Replay<FrameCounterReplay, gdr::Input<>>("GalaxyFrameCounter", 1) {}
};

geode::Result<std::vector<ReplayInput>> readReplay(asp::fs::Path const& path, double& framerate) {
    std::ifstream file(path.string(), std::ios::binary);
    if (!file) return geode::Err("Could not open the selected macro.");

    file.seekg(0, std::ios::end);
    auto length = file.tellg();
    if (length <= 0) return geode::Err("The selected macro is empty.");
    file.seekg(0, std::ios::beg);

    std::vector<uint8_t> bytes(static_cast<size_t>(length));
    file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (!file) return geode::Err("Could not read the selected macro.");

    std::vector<ReplayInput> inputs;
    auto ext = std::string(path.extension().value_or(""));
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    if (ext == ".gdr2") {
        auto parsed = FrameCounterReplay::importData(std::span<uint8_t>(bytes));
        if (parsed.isErr()) return geode::Err("Invalid .gdr2 macro: {}", parsed.unwrapErr());
        auto replay = std::move(parsed).unwrap();
        framerate = replay.framerate;
        inputs.reserve(replay.inputs.size());
        for (auto const& input : replay.inputs) {
            inputs.push_back({input.frame, input.player2, input.down});
        }
    } else if (ext == ".gdr") {
        auto parsed = gdr::convert<FrameCounterReplay, gdr::Input<>>(std::span<uint8_t const>(bytes));
        if (parsed.isErr()) return geode::Err("Invalid legacy .gdr macro: {}", parsed.unwrapErr());
        auto replay = std::move(parsed).unwrap();
        framerate = replay.framerate;
        inputs.reserve(replay.inputs.size());
        for (auto const& input : replay.inputs) {
            inputs.push_back({input.frame, input.player2, input.down});
        }
    } else {
        return geode::Err("Only .gdr and .gdr2 macros are supported.");
    }

    if (inputs.empty()) return geode::Err("The macro contains no input events.");
    std::stable_sort(inputs.begin(), inputs.end(), [](auto const& a, auto const& b) {
        if (a.frame != b.frame) return a.frame < b.frame;
        return a.player2 < b.player2;
    });
    return geode::Ok(std::move(inputs));
}

ReplayAnalysis analyze(std::vector<ReplayInput> const& inputs, double framerate) {
    ReplayAnalysis result;
    result.framerate = framerate > 0.0 ? framerate : 240.0;
    result.lastFrame = inputs.back().frame;
    std::array<std::optional<uint64_t>, 2> previous{};

    for (auto const& input : inputs) {
        auto player = input.player2 ? 1u : 0u;
        if (input.down) {
            input.player2 ? ++result.player2Presses : ++result.player1Presses;
        } else {
            input.player2 ? ++result.player2Releases : ++result.player1Releases;
        }

        if (previous[player]) {
            auto gap = input.frame >= *previous[player] ? input.frame - *previous[player] : 0;
            // One-frame spacing is the frame-perfect case. Clamp long waits to the final bucket.
            auto bucket = static_cast<size_t>(gap <= 1 ? 0 : std::min<uint64_t>(gap - 1, 11));
            ++result.gaps[bucket];
        }
        previous[player] = input.frame;
    }
    return result;
}

class FrameCounterResults : public geode::Popup {
protected:
    bool init(ReplayAnalysis const& data) {
        if (!Popup::init(330.f, 300.f)) return false;
        this->setTitle("NAN COUNTER");

        auto addLine = [this](std::string const& text, float y, ccColor3B color = ccWHITE) {
            auto label = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
            label->setAnchorPoint({0.f, 0.5f});
            label->setScale(0.42f);
            label->setColor(color);
            m_mainLayer->addChildAtPosition(label, Anchor::Center, {-115.f, y});
        };

        addLine(fmt::format("MACRO: {} frames | {:.0f} TPS", data.lastFrame, data.framerate), 105.f);
        addLine(fmt::format("P1  Hold {}  Release {}", data.player1Presses, data.player1Releases), 78.f, {130, 210, 255});
        addLine(fmt::format("P2  Hold {}  Release {}", data.player2Presses, data.player2Releases), 54.f, {255, 190, 110});
        addLine(fmt::format("1-frame perfect: {}", data.gaps[0]), 22.f, {255, 90, 120});
        for (size_t i = 1; i < data.gaps.size(); ++i) {
            auto label = CCLabelBMFont::create(
                fmt::format("{}-{} frames: {}", i, i + 1, data.gaps[i]).c_str(), "bigFont.fnt"
            );
            label->setAnchorPoint({0.f, 0.5f});
            label->setScale(0.32f);
            label->setColor({210, 220, 245});
            auto col = static_cast<int>((i - 1) % 2);
            auto row = static_cast<int>((i - 1) / 2);
            m_mainLayer->addChildAtPosition(label, Anchor::Center, {col == 0 ? -58.f : 72.f, -8.f - row * 22.f});
        }
        addLine(fmt::format("12+ frames: {}", data.gaps[11]), -118.f, {190, 190, 205});
        return true;
    }

public:
    static FrameCounterResults* create(ReplayAnalysis const& data) {
        auto ret = new FrameCounterResults();
        if (ret->init(data)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};
} // namespace

class $modify(FrameCounterPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto menu = CCMenu::create();
        auto button = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Import", "goldFont.fnt", "GJ_button_01.png", .55f),
            this,
            menu_selector(FrameCounterPauseLayer::onImportMacro)
        );
        button->setID("frame-counter-import-button"_spr);
        menu->addChild(button);

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        menu->setPosition({winSize.width - 48.f, winSize.height - 35.f});
        this->addChild(menu, 1000);
    }

    void onImportMacro(CCObject*) {
        using namespace geode::utils;
        file::FilePickOptions options;
        options.filters.push_back({"GDR macros", {"*.gdr", "*.gdr2"}});
        async::spawn(file::pick(file::PickMode::OpenFile, std::move(options)), [](file::PickResult result) {
            if (!result) {
                FLAlertLayer::create("Import failed", fmt::format("{}", result.unwrapErr()), "OK")->show();
                return;
            }
            auto maybePath = std::move(result).unwrap();
            if (!maybePath) return;

            double framerate = 240.0;
            auto parsed = readReplay(*maybePath, framerate);
            if (parsed.isErr()) {
                FLAlertLayer::create("Import failed", fmt::format("{}", parsed.unwrapErr()), "OK")->show();
                return;
            }
            auto inputs = std::move(parsed).unwrap();
            auto analysis = analyze(inputs, framerate);
            if (auto popup = FrameCounterResults::create(analysis)) popup->show();
        });
    }
};
