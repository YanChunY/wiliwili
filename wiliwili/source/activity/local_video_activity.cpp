//
// Local video browser / player
//

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <system_error>

#include <fmt/format.h>
#include <cpr/filesystem.h>
#include <borealis/core/application.hpp>
#include <borealis/core/i18n.hpp>
#include <borealis/views/cells/cell_detail.hpp>
#include <borealis/views/label.hpp>
#include <borealis/views/scrolling_frame.hpp>

#include "activity/local_video_activity.hpp"
#include "utils/config_helper.hpp"
#include "view/button_close.hpp"
#include "view/video_view.hpp"

using namespace brls::literals;
namespace fs = cpr::fs;

static const char* videoExtensions[] = {
    ".mp4", ".mkv", ".webm", ".mov", ".avi", ".flv", ".ts", ".m4v", ".mpg", ".mpeg",
};

static std::string lowerExtension(const fs::path& path) {
    std::string ext = path.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return (char)std::tolower(c); });
    return ext;
}

static bool isVideoFile(const fs::path& path) {
    std::string ext = lowerExtension(path);
    for (const char* allowed : videoExtensions) {
        if (ext == allowed) return true;
    }
    return false;
}

static void playLocalVideo(const std::string& path) {
    auto* container = new brls::Box();
    container->setWidthPercentage(100);
    container->setHeightPercentage(100);

    auto* video = new VideoView();
    video->setWidthPercentage(100);
    video->setHeightPercentage(100);
    video->setTitle(fs::path(path).filename().string());
    video->setQuality("LOCAL");
    container->addView(video);

    auto* activity = new brls::Activity(container);
    activity->registerAction("hints/cancel"_i18n, brls::BUTTON_B, [video](...) {
        video->stop();
        brls::Application::popActivity();
        return true;
    });
    video->registerCommonActions(activity);

    brls::Application::pushActivity(activity);
    brls::Application::giveFocus(video);
    video->setUrl(path);
    video->resume();
    video->showOSD(true);
}

std::string LocalVideoActivity::getVideoDir() {
#if defined(__SWITCH__)
    return "/switch/wiliwili/videos";
#elif defined(__PSV__)
    return "ux0:/data/wiliwili/videos";
#elif defined(PS4)
    return "/data/wiliwili/videos";
#else
    return ProgramConfig::instance().getConfigDir() + "/videos";
#endif
}

void LocalVideoActivity::onContentAvailable() {
    this->registerAction("hints/cancel"_i18n, brls::BUTTON_B, [](...) {
        brls::Application::popActivity();
        return true;
    });
    closebtn->registerClickAction([](...) {
        brls::Application::popActivity();
        return true;
    });

    pathLabel->setText(fmt::format("{}: {}", "wiliwili/local_video/path"_i18n, getVideoDir()));
    reload();
}

void LocalVideoActivity::reload() {
    while (!list->getChildren().empty()) {
        list->removeView(list->getChildren().back());
    }

    std::string dir = getVideoDir();
    std::error_code ec;
    fs::create_directories(dir, ec);

    std::vector<std::string> videos;
    if (fs::exists(dir, ec) && fs::is_directory(dir, ec)) {
        for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
            if (it->is_regular_file(ec) && isVideoFile(it->path())) videos.push_back(it->path().string());
        }
    }

    std::sort(videos.begin(), videos.end());
    if (videos.empty()) {
        auto* hint = new brls::Label();
        hint->setWidthPercentage(100);
        hint->setHeight(100);
        hint->setFontSize(18);
        hint->setTextColor(brls::Application::getTheme()["font/grey"]);
        hint->setText(fmt::format("wiliwili/local_video/empty"_i18n, dir));
        list->addView(hint);
        return;
    }

    for (const std::string& path : videos) {
        auto* cell = new brls::DetailCell();
        cell->setText(fs::path(path).filename().string());

        std::error_code sizeError;
        uint64_t bytes = fs::file_size(path, sizeError);
        if (!sizeError) {
            cell->setDetailText(fmt::format("{:.1f} MB", bytes / 1024.0 / 1024.0));
        } else {
            cell->setDetailText(lowerExtension(path));
        }

        cell->registerClickAction([path](...) {
            playLocalVideo(path);
            return true;
        });
        list->addView(cell);
    }
}
